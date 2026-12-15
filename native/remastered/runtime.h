#ifndef STARDROID_HD2_RUNTIME_H
#define STARDROID_HD2_RUNTIME_H

#include "geometry.h"
#include "lighting.h"
#include "memory_policy133.h"
#include "../diagnostics159.h"
#include <atomic>
#include <cerrno>
#include <fcntl.h>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <deque>
#include <chrono>
#include <sys/stat.h>
#include <sys/mman.h>
#include <unordered_map>
#include <list>
#include <unistd.h>

namespace stardroid { namespace remastered { namespace live {

// The Android frame loop opts in. Offline import/verification tools retain
// synchronous get(), and can explicitly drain the worker for exact captures.
inline std::atomic<bool> async_render159{false};
#ifdef STARDROID_ASYNC159_TEST
inline void (*async_decode_hook159)()=nullptr;
#endif

#include "catalog.h"

constexpr size_t max_file_bytes = 64u * 1024u * 1024u;
// Accepted asset limit, independent of the device's retained-cache profile.
// The largest shipped HD2 nuke animation is 61 MiB decoded.
constexpr size_t max_pack_bytes = 128u * 1024u * 1024u;

struct Texel { uint8_t r, g, b, a, team; };
static_assert(sizeof(Texel) == 5, "HD2 atlas byte budget assumes packed samples");
inline uint64_t next_gpu_identity() {
    static std::atomic<uint64_t> serial{1};
    return serial.fetch_add(1,std::memory_order_relaxed);
}
struct Pose {
    int left = 0, top = 0, width = 0, height = 0, stride = 0;
    const Texel* first = nullptr;
    const MaterialTexel* material = nullptr;
    // Zero marks transient/dynamic samples. Nonzero identities never alias a
    // decoded allocation after cache eviction or graphics-pack replacement.
    uint64_t gpu_identity = 0;
    bool empty() const { return first == nullptr; }
};
struct Sprite {
    enum class MaterialError { None, Memory, Format };
    MaterialError material_error=MaterialError::None;
    // A valid animation can mix lit poses with diffuse-only poses (burrow
    // markers and death effects). Remember that the optional layer was checked.
    bool baked_only197=false;
    // Keep raw per-frame geometry for bounded, Classic-validated draw anchors.
    Frame source_frame198;
    std::vector<Texel> atlas;
    std::vector<MaterialTexel> material;
    std::vector<Pose> poses;
    size_t bytes = 0;
};

// Open through the immutable generation descriptor. No pathname supplied by
// an archive can escape this directory or be replaced by a symlink.
struct Descriptor {
    int fd;
    explicit Descriptor(int value) : fd(value) {}
    ~Descriptor() { if (fd >= 0) ::close(fd); }
    Descriptor(const Descriptor&) = delete;
    Descriptor& operator=(const Descriptor&) = delete;
};
inline Limits sprite_limits() {
    Limits limits;
    limits.max_file_bytes = max_file_bytes;
    limits.max_frames = 1024;
    limits.max_dimension = 4096;
    limits.max_decoded_pixels = 16u * 1024u * 1024u;
    limits.max_working_pixels = 32u * 1024u * 1024u;
    return limits;
}
inline std::vector<uint8_t> read_file(int root, const char* name, size_t limit, bool optional = false) {
    Descriptor file(::openat(root, name, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK));
    if (file.fd < 0) {
        if (optional && errno == ENOENT) return {};
        throw FormatError("Cannot open HD2 asset");
    }
    struct stat st{};
    if (fstat(file.fd, &st) || !S_ISREG(st.st_mode) || st.st_size <= 0 || uint64_t(st.st_size) > limit)
        throw FormatError("Invalid HD2 asset file");
    std::vector<uint8_t> input(size_t(st.st_size));
    size_t done = 0;
    while (done < input.size()) {
        const ssize_t n = ::read(file.fd, input.data() + done, input.size() - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) throw FormatError("Truncated HD2 asset");
        done += size_t(n);
    }
    return input;
}
inline size_t sprite_bytes(const Anim& anim) {
    const auto& names = anim.layer_names();
    const auto it = std::find(names.begin(), names.end(), "diffuse");
    if (it == names.end()) throw FormatError("Missing diffuse layer");
    const auto& texture = anim.textures()[size_t(it - names.begin())];
    if (!texture.present()) throw FormatError("Missing diffuse texture");
    const uint64_t size = uint64_t(texture.width) * texture.height * sizeof(Texel)
                        + anim.frames().size() * sizeof(Pose);
    if (size > max_pack_bytes) throw FormatError("HD2 sprite cache exceeds budget");
    return size_t(size);
}
inline bool has_frame_material(const Anim& anim, size_t frame) {
    return !(anim.frames().at(frame).flags & Frame::unlit) && anim.has_layer("bright");
}
inline size_t frame_bytes(const Anim& anim,size_t frame,bool material=true) {
    const auto crop=anim.frame_bounds(frame);
    const size_t pixels=size_t(crop.width)*crop.height;
    material=material && has_frame_material(anim, frame);
    // Retain the accepted-frame limits; the packed decoder itself now needs
    // only the final 5/19 bytes per pixel, with constant-size DDS block scratch.
    if(pixels*(material?47u:13u)>64u*1024u*1024u)throw FormatError("HD2 frame working set exceeds budget");
    return pixels*(sizeof(Texel)+(material?sizeof(MaterialTexel):0))+sizeof(Pose);
}
inline std::shared_ptr<Sprite> decode_body(const Anim& anim,const Body& body,size_t frame,bool material=true) {
    auto sprite=std::make_shared<Sprite>();
    sprite->baked_only197 = (anim.frames().at(frame).flags & Frame::unlit) != 0;
    sprite->source_frame198=anim.frames().at(frame);
    sprite->bytes=frame_bytes(anim,frame,false);
    const auto crop=anim.frame_bounds(frame);
    if(!crop.width || !crop.height){sprite->poses.emplace_back();return sprite;}
    const size_t pixels=size_t(crop.width)*crop.height;
    sprite->atlas.resize(pixels);
    anim.visit_frame_layer("diffuse",frame,[&](size_t p,uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
        sprite->atlas[p]={r,g,b,a,0};
    });
    if(anim.has_layer("teamcolor"))anim.visit_frame_layer("teamcolor",frame,
        [&](size_t p,uint8_t r,uint8_t,uint8_t,uint8_t){sprite->atlas[p].team=r;});
    if(material && has_frame_material(anim, frame)) {
        try {
            frame_bytes(anim,frame,true);
            sprite->material.resize(pixels);
            bool bright_coverage197=false;
            anim.visit_frame_layer("bright",frame,[&](size_t p,uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
                auto& m=sprite->material[p];m.bright[0]=r;m.bright[1]=g;m.bright[2]=b;m.alpha=a;
                m.nx=m.ny=128;m.ao=255;bright_coverage197|=a!=0;
            });
            // Bright is authoritative where it contains artwork. A completely
            // transparent crop supplies no lit pose; retain this frame's baked
            // diffuse art instead of replacing its coverage with zero alpha.
            sprite->baked_only197=!bright_coverage197 && std::any_of(
                sprite->atlas.begin(),sprite->atlas.end(),[](const Texel& p){return p.a!=0;});
            if(sprite->baked_only197)std::vector<MaterialTexel>().swap(sprite->material);
            else {
                if(anim.has_layer("normal"))anim.visit_frame_layer("normal",frame,
                    [&](size_t p,uint8_t r,uint8_t,uint8_t,uint8_t a){sprite->material[p].nx=r;sprite->material[p].ny=a;});
                if(anim.has_layer("specular"))anim.visit_frame_layer("specular",frame,
                    [&](size_t p,uint8_t r,uint8_t g,uint8_t b,uint8_t){auto& m=sprite->material[p];m.spec[0]=r;m.spec[1]=g;m.spec[2]=b;});
                if(anim.has_layer("ao_depth"))anim.visit_frame_layer("ao_depth",frame,
                    [&](size_t p,uint8_t,uint8_t g,uint8_t,uint8_t a){sprite->material[p].ao=g;sprite->material[p].depth=a;});
                if(anim.has_layer("emissive"))anim.visit_frame_layer("emissive",frame,
                    [&](size_t p,uint8_t r,uint8_t g,uint8_t b,uint8_t){auto& m=sprite->material[p];m.emit[0]=r;m.emit[1]=g;m.emit[2]=b;});
                sprite->bytes=frame_bytes(anim,frame,true);
            }
        } catch(const std::bad_alloc&) {
            std::vector<MaterialTexel>().swap(sprite->material);sprite->material_error=Sprite::MaterialError::Memory;
        } catch(const FormatError&) {
            std::vector<MaterialTexel>().swap(sprite->material);sprite->material_error=Sprite::MaterialError::Format;
        }
    }
    // Ten shipped effects/doodads omit the canvas but retain classic anchors.
    const auto rect=place_frame_hd2(anim.frames()[frame],
        anim.canvas_width_hd()?anim.canvas_width_hd():uint16_t(body.grp_width*4),
        anim.canvas_height_hd()?anim.canvas_height_hd():uint16_t(body.grp_height*4),0,0,false);
    sprite->poses.push_back({rect.left,rect.top,int(crop.width),int(crop.height),int(crop.width),sprite->atlas.data(),sprite->material.empty()?nullptr:sprite->material.data(),next_gpu_identity()});
    return sprite;
}
struct Mapping {
    void* pointer=MAP_FAILED;size_t size=0;
    Mapping(int fd,size_t bytes):size(bytes){pointer=::mmap(nullptr,size,PROT_READ,MAP_PRIVATE,fd,0);}
    ~Mapping(){if(pointer!=MAP_FAILED)::munmap(pointer,size);}
    Mapping(const Mapping&)=delete;Mapping&operator=(const Mapping&)=delete;
};
inline std::shared_ptr<const Anim> map_animation(int root,const char* name,size_t* mapped_bytes=nullptr) {
    Descriptor file(::openat(root,name,O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK));
    if(file.fd<0){if(errno==ENOENT)return {};throw FormatError("Cannot open HD2 animation");}
    struct stat st{};
    if(fstat(file.fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>max_file_bytes)
        throw FormatError("Invalid HD2 animation file");
    auto mapping=std::make_shared<Mapping>(file.fd,size_t(st.st_size));
    if(mapping->pointer==MAP_FAILED)throw FormatError("Cannot map HD2 animation");
    auto anim=std::make_shared<Anim>(Anim::parse_view(static_cast<const uint8_t*>(mapping->pointer),
        mapping->size,mapping,sprite_limits()));
    if(mapped_bytes)*mapped_bytes=mapping->size;
    return anim;
}
struct Pack {
    const std::string directory;
    Descriptor root;
    Descriptor structure_root;
    const std::string structure_directory;
    const unsigned structure_styles;
    std::array<bool, body_count> structure_slots{};
    int animation_root(size_t slot) const { return structure_slots[slot] ? structure_root.fd : root.fd; }
    std::array<int,body_count> source;
    // Cartooned deliberately has no separate art for some stock shadow images.
    // A successful empty draw keeps those absences from falling back to Classic.
    // This mask is created by the importer from the verified skin manifest.
    std::array<bool, body_count> shadow_relation{};
    std::array<bool,body_count> hidden_shadows141{};
    std::shared_ptr<const Sprite> hidden_shadow_sprite141;
    mutable std::array<std::shared_ptr<const Anim>,body_count> animations;
    mutable std::array<size_t,body_count> animation_bytes{};
    LightTable lights;
    size_t count=0,direct_count=0;
    mutable size_t bytes=0,peak_bytes=0,loads=0,evictions=0;
    mutable size_t hits=0,misses=0,decode_failures=0,allocation_failures=0,material_fallbacks=0,material_errors=0,material_upgrades=0,pressure_failures=0;
    struct Cached {std::shared_ptr<const Sprite> sprite;std::list<uint32_t>::iterator recent;bool material_blocked=false;};
    mutable std::unordered_map<uint32_t,Cached> cache;
    mutable std::list<uint32_t> recent;
    mutable std::mutex mutex;
    struct Request159 {uint32_t key=0;uint64_t epoch=0;bool material=false,urgent=false;};
    static constexpr size_t async_queue_limit159=128,async_failure_limit159=128;
    mutable std::condition_variable async_cv159;
    mutable std::thread async_thread159;
    mutable std::deque<Request159> async_queue159;
    mutable std::deque<uint32_t> async_failed159;
    mutable Request159 async_inflight159;
    mutable bool async_busy159=false,async_stop159=false;
    mutable uint64_t async_epoch159=1;
    mutable size_t async_reserved159=0,async_peak_reserved159=0;
    mutable size_t async_requested159=0,async_completed159=0,async_deduplicated159=0,
        async_dropped159=0,async_canceled159=0,async_queue_peak159=0;
    static constexpr size_t max_cached_frames=8192;
    explicit Pack(std::string dir, std::string structures = {}, unsigned styles = 7):directory(std::move(dir)),root(directory.empty()?-1:
        ::open(directory.c_str(),O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)),
        structure_root(structures.empty() ? -1 : ::open(structures.c_str(), O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC)),
        structure_directory(std::move(structures)), structure_styles(styles) {source.fill(-1);}
    Pack(const Pack&)=delete;Pack&operator=(const Pack&)=delete;
    ~Pack() {
        {std::lock_guard<std::mutex> lock(mutex);async_stop159=true;++async_epoch159;async_queue159.clear();}
        async_cv159.notify_all();
        // The worker owns no Pack reference; all of its buffers, mappings and
        // immutable directory descriptor outlive this join.
        if(async_thread159.joinable())async_thread159.join();
    }

    struct AsyncStats159 {
        size_t queued,inflight,reserved,peak_reserved,requested,completed,deduplicated,dropped,canceled,queue_peak;
    };
    AsyncStats159 async_stats159() const {
        std::lock_guard<std::mutex> lock(mutex);
        return {async_queue159.size(),size_t(async_busy159),async_reserved159,async_peak_reserved159,
            async_requested159,async_completed159,async_deduplicated159,async_dropped159,async_canceled159,async_queue_peak159};
    }
    // Testing/loading-screen barrier only: never called by the live draw path.
    bool drain_async159(unsigned timeout_ms=5000) const {
        std::unique_lock<std::mutex> lock(mutex);
        return async_cv159.wait_for(lock,std::chrono::milliseconds(timeout_ms),[&]{return !async_busy159&&async_queue159.empty();});
    }

    struct MemoryStats133 {
        size_t decoded_bytes,decoded_entries,mapped_bytes,mapped_count,cache_limit;
    };
    MemoryStats133 memory_stats133() const {
        std::lock_guard<std::mutex> lock(mutex);
        MemoryStats133 out{bytes,cache.size(),0,0,memory_limits133(memory_profile133()).sprite_bytes};
        for(size_t i=0;i<body_count;++i)if(animations[i]){out.mapped_bytes+=animation_bytes[i];++out.mapped_count;}
        return out;
    }
    void release_memory133() const {
        std::lock_guard<std::mutex> lock(mutex);
        ++async_epoch159;async_canceled159+=async_queue159.size();async_queue159.clear();async_failed159.clear();
        // A draw's shared Sprite lease owns its pixels independently. Dropping
        // our reference cannot invalidate a pose that the draw still borrows.
        decltype(cache)().swap(cache);
        decltype(recent)().swap(recent);
        bytes=0;
        for(auto& anim:animations)anim.reset();
        animation_bytes.fill(0);
        async_cv159.notify_all();
    }
private:
    bool request159(uint32_t key,bool material,bool urgent) const {
        // Caller holds the short cache lock. Queue entries own no decoded art.
        if(async_stop159 || memory_profile133()==CLASSIC133)return false;
        if(std::find(async_failed159.begin(),async_failed159.end(),key)!=async_failed159.end())return false;
        for(auto it=async_queue159.begin();it!=async_queue159.end();++it)if(it->key==key&&it->epoch==async_epoch159){
            const bool promote=urgent&&!it->urgent;it->material|=material;it->urgent|=urgent;
            if(promote)std::rotate(async_queue159.begin(),it,std::next(it));
            ++async_deduplicated159;return true;
        }
        if(async_busy159&&async_inflight159.key==key&&async_inflight159.epoch==async_epoch159&&
           (!material||async_inflight159.material)){++async_deduplicated159;return true;}
        try {
            if(async_queue159.size()>=async_queue_limit159){
                if(!urgent){++async_dropped159;return false;}
                auto victim=std::find_if(async_queue159.rbegin(),async_queue159.rend(),[](const auto& r){return !r.urgent;});
                if(victim==async_queue159.rend()){++async_dropped159;return false;}
                async_queue159.erase(std::next(victim).base());++async_dropped159;
            }
            const Request159 request{key,async_epoch159,material,urgent};
            // Current frames precede predictions, keeping the visible scene
            // responsive after a pan even when old prefetches filled the queue.
            if(urgent){auto pos=std::find_if(async_queue159.begin(),async_queue159.end(),[](const auto& r){return !r.urgent;});async_queue159.insert(pos,request);}
            else async_queue159.push_back(request);
            ++async_requested159;async_queue_peak159=std::max(async_queue_peak159,async_queue159.size());
            if(!async_thread159.joinable())async_thread159=std::thread([this]{worker159();});
            async_cv159.notify_one();return true;
        } catch(const std::exception&) {++allocation_failures;++async_dropped159;async_queue159.clear();async_cv159.notify_all();return false;}
    }
    void fail_request159(uint32_t key) const {
        try {if(async_failed159.size()>=async_failure_limit159)async_failed159.pop_front();async_failed159.push_back(key);}
        catch(const std::bad_alloc&) {} // Negative caching is optional.
    }
    void worker159() const {
        for(;;){
            Request159 request;std::shared_ptr<const Anim> anim;
            {
                std::unique_lock<std::mutex> lock(mutex);
                async_cv159.wait(lock,[&]{return async_stop159||!async_queue159.empty();});
                if(async_stop159)return;
                request=async_queue159.front();async_queue159.pop_front();
                async_busy159=true;async_inflight159=request;
                anim=animations[request.key/1024];
            }
            const size_t slot=request.key/1024,frame=request.key%1024;
            std::shared_ptr<Sprite> decoded;size_t mapped=0;bool blocked=false,failed=false,canceled=false,invalid=false;
            try {
                // File mapping, parsing and DDS decoding are all outside the
                // cache lock. The renderer can read warm art during this work.
                if(!anim){anim=map_animation(animation_root(slot),bodies[slot].filename,&mapped);
                    if(!anim||anim->scale()!=2||anim->frames().size()!=bodies[slot].frames)throw FormatError("Incompatible HD2 sprite");
                    sprite_bytes(*anim);}
                bool material=request.material && has_frame_material(*anim, frame);
                size_t need=frame_bytes(*anim,frame,false);
                if(material){try{need=frame_bytes(*anim,frame,true);}catch(const FormatError&){material=false;blocked=true;}}
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    canceled=async_stop159||request.epoch!=async_epoch159||memory_profile133()==CLASSIC133;
                    if(!canceled){
                        auto old=cache.find(request.key);
                        if(old!=cache.end()&&(!material||!old->second.sprite->material.empty()||old->second.sprite->baked_only197||
                           old->second.material_blocked||old->second.sprite->material_error!=Sprite::MaterialError::None))canceled=true;
                        else {
                            if(!make_room(need,request.key,old==cache.end())){
                                if(old!=cache.end()){old->second.material_blocked=true;++material_fallbacks;failed=true;}
                                else {material=false;blocked=true;need=frame_bytes(*anim,frame,false);
                                    if(!make_room(need,request.key,true)){++pressure_failures;failed=true;}}
                            }
                            if(!failed){async_reserved159=need;async_peak_reserved159=std::max(async_peak_reserved159,need);}
                        }
                    }
                }
                if(!canceled&&!failed){
#ifdef STARDROID_ASYNC159_TEST
                    if(async_decode_hook159)async_decode_hook159();
#endif
                    native_diagnostics159::Scope timing(native_diagnostics159::Stage::AssetDecode);
                    decoded=decode_body(*anim,bodies[slot],frame,material);
                }
            } catch(const std::bad_alloc&){failed=true;std::lock_guard<std::mutex> lock(mutex);++allocation_failures;++decode_failures;}
              catch(const std::exception&){failed=true;invalid=true;std::lock_guard<std::mutex> lock(mutex);++decode_failures;}
            {
                std::lock_guard<std::mutex> lock(mutex);
                const bool stale=async_stop159||request.epoch!=async_epoch159||memory_profile133()==CLASSIC133;
                if(stale)++async_canceled159;
                else if(decoded){
                    auto found=cache.find(request.key);
                    if(make_room(decoded->bytes,request.key,found==cache.end())){
                        try {
                            if(found!=cache.end()){bytes-=found->second.sprite->bytes;found->second.sprite=decoded;
                                found->second.material_blocked=blocked;recent.splice(recent.begin(),recent,found->second.recent);++material_upgrades;}
                            else {
                                recent.push_front(request.key);
                                try {cache.emplace(request.key,Cached{decoded,recent.begin(),blocked});}
                                catch(...){recent.pop_front();throw;}
                            }
                            bytes+=decoded->bytes;peak_bytes=std::max(peak_bytes,bytes);++loads;++async_completed159;
                            if(blocked||decoded->material_error!=Sprite::MaterialError::None)++material_fallbacks;
                            if(decoded->material_error==Sprite::MaterialError::Format)++material_errors;
                            if(decoded->material_error==Sprite::MaterialError::Memory)++allocation_failures;
                            if(!animations[slot]){animations[slot]=anim;animation_bytes[slot]=mapped;}
                        }catch(const std::bad_alloc&){++allocation_failures;}
                    }else ++pressure_failures;
                }else if(invalid)fail_request159(request.key);
                async_reserved159=0;async_busy159=false;async_cv159.notify_all();
            }
        }
    }
    // Caller holds mutex. Both emitter metadata and decoded frames reopen
    // through the same immutable generation and repeat the import checks.
    std::shared_ptr<const Anim> animation_locked133(size_t slot,bool retain) const {
        auto anim=animations[slot];
        if(!anim) {
            size_t mapped=0;anim=map_animation(animation_root(slot),bodies[slot].filename,&mapped);
            if(!anim || anim->scale()!=2 || anim->frames().size()!=bodies[slot].frames)
                throw FormatError("Incompatible HD2 sprite");
            sprite_bytes(*anim);
            if(retain){animations[slot]=anim;animation_bytes[slot]=mapped;}
        }
        return anim;
    }
public:
    void prefetch159(unsigned id,size_t frame,bool material=true,bool urgent=false) const {
        if(!async_render159.load(std::memory_order_relaxed)||id>=body_count||source[id]<0)return;
        const size_t slot=size_t(source[id]);
        if(hidden_shadows141[slot]||frame>=bodies[slot].frames)return;
        const uint32_t key=uint32_t(slot*1024+frame);
        std::lock_guard<std::mutex> lock(mutex);
        if(animations[slot] && !has_frame_material(*animations[slot], frame))material=false;
        const auto found=cache.find(key);
        if(found!=cache.end()&&(!material||!found->second.sprite->material.empty()||found->second.sprite->baked_only197||
           found->second.sprite->poses[0].empty()||found->second.material_blocked||
           found->second.sprite->material_error!=Sprite::MaterialError::None))return;
        request159(key,material,urgent);
    }
    std::shared_ptr<const Sprite> get_for_render159(unsigned id,size_t frame=0,bool material=true) const {
        if(!async_render159.load(std::memory_order_relaxed))return get(id,frame,material);
        if(id>=body_count||source[id]<0)return {};
        const size_t slot=size_t(source[id]);
        if(frame>=bodies[slot].frames)return {};
        if(hidden_shadows141[slot])return hidden_shadow_sprite141;
        const uint32_t key=uint32_t(slot*1024+frame);
        std::lock_guard<std::mutex> lock(mutex);
        // Some valid animations provide baked art only. Their warm frames
        // need no worker request when enhanced lighting is enabled.
        if(animations[slot] && !has_frame_material(*animations[slot], frame))material=false;
        const auto found=cache.find(key);
        if(found!=cache.end()){
            ++hits;recent.splice(recent.begin(),recent,found->second.recent);
            const auto& art=found->second.sprite;
            if(material&&art->material.empty()&&!art->baked_only197&&!art->poses[0].empty()&&!found->second.material_blocked&&
               art->material_error==Sprite::MaterialError::None)request159(key,true,true);
            // Keep the immutable baked frame while optional materials decode.
            return art;
        }
        ++misses;request159(key,material,true);
        // The caller renders the exact Classic frame on a cold miss. Never
        // substitute another direction/animation or remove a visible actor.
        return {};
    }
    bool frame_placement133(unsigned id,size_t frame,FramePlacement& out, uint32_t* flags = nullptr) const {
        out={};
        if(id>=body_count || source[id]<0 || frame>=bodies[id].frames)return false;
        if(hidden_shadows141[size_t(source[id])])return false;
        std::lock_guard<std::mutex> lock(mutex);
        try {
            // An async trim may have dropped this mapping. Queue the frame
            // instead of reopening/parsing an animation on the render thread.
            if(async_render159.load(std::memory_order_relaxed)&&!animations[size_t(source[id])]){
                request159(uint32_t(source[id]*1024+frame),true,true);return false;
            }
            const auto anim=animation_locked133(size_t(source[id]),memory_profile133()!=CLASSIC133);
            const auto& f=anim->frames()[frame];
            if(!f.width || !f.height)return false;
            if(flags) *flags = f.flags;
            // Geometry is copied while the mapping is leased. A subsequent
            // purge cannot leave the lighting pass with a dangling reference.
            const auto& body=bodies[size_t(source[id])];
            out=place_frame_hd2(f,anim->canvas_width_hd()?anim->canvas_width_hd():uint16_t(body.grp_width*4),
                anim->canvas_height_hd()?anim->canvas_height_hd():uint16_t(body.grp_height*4),0,0,false);
            return true;
        } catch(const std::bad_alloc&) {++allocation_failures;++decode_failures;return false;}
          catch(const std::exception&) {++decode_failures;return false;}
    }

    // Cache only the currently requested crop. Large multi-pose atlases (the
    // nuke atlas alone is61MiB) never crowd active units out of the cache.
    // Aliases and repeated units reuse the same image/frame key. Compressed
    // read-only mappings are demand-paged by the OS and need no heap copy.
    bool make_room(size_t needed,uint32_t protected_key,bool new_entry) const {
        const size_t limit=memory_limits133(memory_profile133()).sprite_bytes;
        while(bytes>limit || needed>limit-bytes || (new_entry && cache.size()>=max_cached_frames)) {
            auto candidate=recent.end();
            while(candidate!=recent.begin()) {
                --candidate;
                if(*candidate!=protected_key && cache.at(*candidate).sprite.use_count()==1)break;
            }
            if(candidate==recent.end() || *candidate==protected_key || cache.at(*candidate).sprite.use_count()!=1)return false;
            auto entry=cache.find(*candidate);bytes-=entry->second.sprite->bytes;
            recent.erase(candidate);cache.erase(entry);++evictions;
        }
        return true;
    }
    std::shared_ptr<const Sprite> get(unsigned id,size_t frame=0,bool want_material=true) const {
        if(id>=body_count || source[id]<0)return {};
        const size_t slot=size_t(source[id]);
        if(frame>=bodies[slot].frames)return {};
        if(hidden_shadows141[slot])return hidden_shadow_sprite141;
        const uint32_t key=uint32_t(slot*1024+frame);
        std::lock_guard<std::mutex>lock(mutex);
        const size_t limit=memory_limits133(memory_profile133()).sprite_bytes;
        std::shared_ptr<const Anim> anim;
        try {
            anim=animation_locked133(slot,limit!=0);
            // A renderer may have borrowed the active Pack just before a
            // Classic switch. Finish that draw without repopulating HD caches.
            if(!limit)return decode_body(*anim,bodies[slot],frame,want_material);
        } catch(const std::bad_alloc&) {++allocation_failures;++decode_failures;return {};}
          catch(const std::exception&) {++decode_failures;return {};}
        auto found=cache.find(key);
        want_material=want_material && has_frame_material(*anim, frame);
        if(found!=cache.end()) {
            ++hits;
            recent.splice(recent.begin(),recent,found->second.recent);
            const auto& art=found->second.sprite;
            if(!want_material || !art->material.empty() || art->baked_only197 || art->poses[0].empty() || art->material_error!=Sprite::MaterialError::None || found->second.material_blocked)return art;
            // Upgrade an unborrowed baked frame when lighting is first needed.
            // Pinned frames stay immutable; they can be upgraded on a later draw.
            if(art.use_count()>1)return art;
        } else ++misses;
        try {
            // Base art is mandatory. Optional lighting may have a larger valid
            // working set, so admit it separately without losing usable HD art.
            size_t need=frame_bytes(*anim,frame,false);
            bool material_blocked=false;
            if(want_material) {
                try {need=frame_bytes(*anim,frame,true);}
                catch(const FormatError&) {want_material=false;material_blocked=true;++material_errors;++material_fallbacks;}
            }
            if(need>limit)return found==cache.end()?std::shared_ptr<const Sprite>():found->second.sprite;
            // During an upgrade reserve both the old and new buffers until the
            // replacement is complete. Never evict a borrowed or current frame.
            if(!make_room(need,key,found==cache.end())) {
                if(found!=cache.end()) {
                    found->second.material_blocked=true;++material_fallbacks;
                    return found->second.sprite;
                }
                want_material=false;material_blocked=true;need=frame_bytes(*anim,frame,false);
                if(!make_room(need,key,true)){++pressure_failures;return {};}
                ++material_fallbacks;
            }
            auto sprite=decode_body(*anim,bodies[slot],frame,want_material);
            if(sprite->material_error!=Sprite::MaterialError::None) {
                ++material_fallbacks;
                if(sprite->material_error==Sprite::MaterialError::Format)++material_errors;
                else ++allocation_failures;
            }
            if(found!=cache.end()) {
                bytes-=found->second.sprite->bytes;
                found->second.sprite=sprite;found->second.material_blocked=material_blocked;++material_upgrades;
            } else {
                bool linked=false;
                try {
                    recent.push_front(key);linked=true;
                    cache.emplace(key,Cached{sprite,recent.begin(),material_blocked});
                } catch(const std::bad_alloc&) {
                    if(linked)recent.pop_front();
                    // Cache bookkeeping is optional once the HD frame exists.
                    // Return it for this draw without charging retained bytes.
                    ++allocation_failures;++loads;return sprite;
                } catch(...) {if(linked)recent.pop_front();throw;}
            }
            bytes+=sprite->bytes;peak_bytes=std::max(peak_bytes,bytes);++loads;
            return sprite;
        } catch(const std::bad_alloc&) {
            ++allocation_failures;++decode_failures;
            if(found!=cache.end()){found->second.material_blocked=true;++material_fallbacks;}
            return found==cache.end()?std::shared_ptr<const Sprite>():found->second.sprite;
        } catch(const std::exception&) {
            ++decode_failures;
            if(found!=cache.end()){found->second.material_blocked=true;++material_fallbacks;}
            return found==cache.end()?std::shared_ptr<const Sprite>():found->second.sprite;
        }
    }
};
inline std::shared_ptr<const Pack> active_pack;
inline std::mutex loader_mutex;
// Keep the validated generation catalog in Classic, without decoded frames
// or compressed animation mappings. Returning to HD opens only needed art.
inline std::shared_ptr<const Pack> prepared_pack;
inline std::string prepared_directory;

inline void set_memory_profile133(int profile) {
    std::lock_guard<std::mutex> guard(loader_mutex);
    if(profile!=BASE133 && profile!=EXPANDED133)profile=CLASSIC133;
    const int previous=memory_profile133();
    if(profile!=CLASSIC133)configured_hd_profile133=profile;
    active_memory_profile133.store(profile,std::memory_order_relaxed);
    if(prepared_pack && (profile==CLASSIC133 ||
        memory_limits133(profile).sprite_bytes<memory_limits133(previous).sprite_bytes))
        prepared_pack->release_memory133();
}
inline void trim_memory133() {
    std::lock_guard<std::mutex> guard(loader_mutex);
    if(prepared_pack)prepared_pack->release_memory133();
}

// Stock image IDs from the PreSale manifest. Images 180 and 275 inherit their canonical sprite.
inline unsigned building_skin_group(size_t image) {
    if (image == 63 || image == 276 || image == 277) return 1; // Korhal Command Center
    if (image >= 70 && image <= 75) return 2; // Char Hatchery, Lair and Hive
    if (image == 179 || image == 181 || image == 182) return 4; // Aiur Nexus
    return 0;
}
inline std::shared_ptr<Pack> read_pack(const std::string& directory, const std::string& structures = {}, unsigned styles = 7) {
    auto pack = std::make_shared<Pack>(directory, structures, styles);
    if (directory.empty()) return pack;
    if (pack->root.fd < 0) throw FormatError("Cannot open HD2 sprite directory");
    const auto hidden = read_file(pack->root.fd, "carbot-hidden-shadows.bin", body_count, true);
    if (!hidden.empty()) {
        if (hidden.size() != body_count) throw FormatError("Invalid Cartooned shadow mask");
        bool any = false;
        for (size_t i=0; i<body_count; ++i) {
            if (hidden[i] > 1 || (hidden[i] && bodies[i].modifier != 10))
                throw FormatError("Invalid Cartooned shadow image");
            pack->hidden_shadows141[i] = hidden[i] != 0;
            any |= hidden[i] != 0;
        }
        if (any) {
            auto sprite = std::make_shared<Sprite>();
            sprite->poses.emplace_back();
            pack->hidden_shadow_sprite141 = std::move(sprite);
        }
    }
    std::array<int, body_count> aliases;
    aliases.fill(-1);
    const auto relations = read_file(pack->root.fd, "images.rel", body_count * 8, true);
    if (!relations.empty()) {
        if (relations.size() != body_count * 8) throw FormatError("Invalid HD2 image relations");
        auto u32 = [&](size_t at) { return uint32_t(relations[at]) | uint32_t(relations[at+1]) << 8 |
            uint32_t(relations[at+2]) << 16 | uint32_t(relations[at+3]) << 24; };
        for (size_t i=0; i<body_count; ++i) {
            const auto relation = u32(i*8);
            pack->shadow_relation[i] = relation == 8;
            if (relation != 512) continue;
            const uint32_t target = u32(i*8+4);
            if (target >= body_count || target == i) throw FormatError("Invalid HD2 image alias");
            aliases[i] = int(target);
        }
    }
    for (size_t i=0; i<body_count; ++i) {
        if(pack->hidden_shadows141[i]){pack->source[i]=int(i);continue;}
        std::shared_ptr<const Anim> anim;
        if (pack->structure_root.fd >= 0 && (styles & building_skin_group(i))) {
            try {
                anim = map_animation(pack->structure_root.fd, bodies[i].filename, &pack->animation_bytes[i]);
                if (anim && anim->scale() == 2 && anim->frames().size() == bodies[i].frames) {
                    sprite_bytes(*anim);
                    pack->structure_slots[i] = true;
                } else anim.reset();
            } catch (const FormatError&) { anim.reset(); } // An incomplete cosmetic keeps its original art.
        }
        if (!anim) {
            if (aliases[i] >= 0) continue;
            anim=map_animation(pack->root.fd,bodies[i].filename,&pack->animation_bytes[i]);
        }
        if(!anim)continue;
        if(anim->scale()!=2 || anim->frames().size()!=bodies[i].frames)throw FormatError("Incompatible HD2 sprite");
        sprite_bytes(*anim); // Validate maximum dimensions and diffuse availability.
        pack->animations[i]=std::move(anim);
        pack->source[i]=int(i);++pack->direct_count;
    }
    for (size_t i=0; i<body_count; ++i) {
        if (pack->source[i] >= 0) { ++pack->count; continue; }
        int target = aliases[i];
        size_t depth = 0;
        while (target >= 0 && pack->source[size_t(target)] < 0 && aliases[size_t(target)] >= 0) {
            if (++depth >= body_count) throw FormatError("Cyclic HD2 image aliases");
            target = aliases[size_t(target)];
        }
        if (target >= 0 && pack->source[size_t(target)] >= 0) {
            const int direct = pack->source[size_t(target)];
            if (bodies[i].frames != bodies[size_t(direct)].frames) throw FormatError("Incompatible HD2 alias frames");
            pack->source[i] = direct;
            ++pack->count;
        }
    }
    // The nested directory is opened without following symlinks as well.
    Descriptor lighting_dir(::openat(pack->root.fd,"anim",O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC));
    if(lighting_dir.fd>=0)pack->lights=LightTable::parse(read_file(lighting_dir.fd,"main.lit",4u*1024u*1024u,true),!hidden.empty());
    else if(errno!=ENOENT)throw FormatError("Invalid lighting directory");
    return pack;
}
inline int configure(const std::string& directory, bool activate) {
    std::lock_guard<std::mutex> guard(loader_mutex);
    try {
        std::shared_ptr<const Pack> replacement = read_pack(directory);
        const int count = int(replacement->count);
        if (activate) {
            if (!count) replacement.reset();
            if(prepared_pack)prepared_pack->release_memory133();
            prepared_pack = replacement;
            prepared_directory = replacement ? directory : "";
            active_memory_profile133.store(replacement?configured_hd_profile133:CLASSIC133,std::memory_order_relaxed);
            std::atomic_store(&active_pack, replacement);
        }
        return count;
    } catch (const std::exception&) { return -1; }
}

inline int select_mode(const std::string& directory, bool enabled, const std::string& structures = {}, unsigned styles = 7) {
    std::lock_guard<std::mutex> guard(loader_mutex);
    try {
        if (directory.empty()) {
            active_memory_profile133.store(CLASSIC133,std::memory_order_relaxed);
            std::atomic_store(&active_pack, std::shared_ptr<const Pack>());
            if(prepared_pack)prepared_pack->release_memory133();
            prepared_pack.reset(); prepared_directory.clear();
            return 0;
        }
        if (!prepared_pack || prepared_directory != directory || prepared_pack->structure_directory != structures || prepared_pack->structure_styles != styles) {
            std::shared_ptr<const Pack> replacement = read_pack(directory, structures, styles);
            if (!replacement->count) return -1;
            if(prepared_pack)prepared_pack->release_memory133();
            prepared_pack = std::move(replacement);
            prepared_directory = directory;
        }
        active_memory_profile133.store(enabled?configured_hd_profile133:CLASSIC133,std::memory_order_relaxed);
        std::atomic_store(&active_pack, enabled ? prepared_pack : std::shared_ptr<const Pack>());
        if(!enabled)prepared_pack->release_memory133();
        return int(prepared_pack->count);
    } catch (const std::exception&) { return -1; }
}

// One lookup per quantized output color. Built when installing the tileset or
// enabling the pack; subsequent image draws only read this 32 KiB table.
struct Palette {
    std::array<uint8_t, 32 * 32 * 32> nearest{};
    bool ready = false;
    bool prepared_once = false;
    std::array<uint8_t,1024> prepared_wpe{};
    void prepare(const uint8_t* wpe) {
        if(prepared_once && std::equal(prepared_wpe.begin(),prepared_wpe.end(),wpe)){ready=true;return;}
        for (int key = 0; key < int(nearest.size()); ++key) {
            const int r = (int((key >> 10) & 31) * 255 + 15) / 31;
            const int g = (int((key >> 5) & 31) * 255 + 15) / 31;
            const int b = (int(key & 31) * 255 + 15) / 31;
            int best = std::numeric_limits<int>::max();
            for (unsigned i = 0; i < 256; ++i) {
                const int dr = r - wpe[i * 4], dg = g - wpe[i * 4 + 1], db = b - wpe[i * 4 + 2];
                const int distance = dr * dr + dg * dg + db * db;
                if (distance < best) { best = distance; nearest[key] = uint8_t(i); }
            }
        }
        std::copy(wpe,wpe+1024,prepared_wpe.begin());
        prepared_once=true;ready = true;
    }
    uint8_t index(unsigned r, unsigned g, unsigned b) const {
        return nearest[(std::min(r,255u) >> 3) * 1024 + (std::min(g,255u) >> 3) * 32 + (std::min(b,255u) >> 3)];
    }
};
// The target is measured in HD2 pixels; centers are camera-relative world
// coordinates. Clip in 64-bit space before narrowing to a visible rectangle.
// Callback receives straight, unquantized RGBA at each covered target texel.
template<class WritePixel>
inline void for_each_texel(const Pose& pose, int cx, int cy, bool flipped, const uint8_t* tint,
                           int width2, int height2, WritePixel&& write, bool material_alpha=false) {
    if (pose.empty() || width2 <= 0 || height2 <= 0) return;
    const int64_t left = int64_t(cx) * 2 + (flipped ? -int64_t(pose.left) - pose.width : pose.left);
    const int64_t top = int64_t(cy) * 2 + pose.top;
    if (left >= width2 || top >= height2 || left + pose.width <= 0 || top + pose.height <= 0) return;
    const int x0 = int(std::max<int64_t>(0, -left));
    const int y0 = int(std::max<int64_t>(0, -top));
    const int x1 = int(std::min<int64_t>(pose.width, width2 - left));
    const int y1 = int(std::min<int64_t>(pose.height, height2 - top));
    const auto tinted = [](uint8_t channel, uint8_t team, uint8_t color) {
        const unsigned factor = 65025u - unsigned(team) * (255u - color);
        return uint8_t((channel * factor + 32512u) / 65025u);
    };
    for (int y = y0; y < y1; ++y) {
        const auto* row = pose.first + size_t(y) * pose.stride;
        for (int x = x0; x < x1; ++x) {
            const auto& t = row[flipped ? pose.width - 1 - x : x];
            const uint8_t alpha=material_alpha && pose.material ? pose.material[size_t(y)*pose.stride+(flipped?pose.width-1-x:x)].alpha : t.a;
            if (!alpha) continue;
            if (t.team) {
                write(int(left+x), int(top+y), tinted(t.r, t.team, tint[0]),
                      tinted(t.g, t.team, tint[1]), tinted(t.b, t.team, tint[2]), alpha);
            } else write(int(left+x), int(top+y), t.r, t.g, t.b, alpha);
        }
    }
}

// Used only by a classic-resolution destination (for example when the 2x
// target exceeds the display memory cap). Preserve preview1's box filter
// and its alpha-weighted team mask, without a second cache or per-draw buffer.
inline void blit_reduced(const Pose& pose, int cx, int cy, bool flipped, const uint8_t* tint,
                         const Palette& palette, const uint8_t* wpe, uint8_t* dst, size_t pitch,
                         int width, int height) {
    if (pose.empty() || width <= 0 || height <= 0) return;
    const int64_t left = int64_t(cx) * 2 + (flipped ? -int64_t(pose.left) - pose.width : pose.left);
    const int64_t top = int64_t(cy) * 2 + pose.top;
    if (left >= int64_t(width) * 2 || top >= int64_t(height) * 2 || left + pose.width <= 0 || top + pose.height <= 0) return;
    const int x0 = int(std::max<int64_t>(0, left / 2));
    const int y0 = int(std::max<int64_t>(0, top / 2));
    const int x1 = int(std::min<int64_t>(width, (left + pose.width + 1) / 2));
    const int y1 = int(std::min<int64_t>(height, (top + pose.height + 1) / 2));
    for (int y = y0; y < y1; ++y) {
        const int fy = int(int64_t(y) * 2 - top);
        for (int x = x0; x < x1; ++x) {
            const int fx = int(int64_t(x) * 2 - left);
            unsigned alpha = 0, color[3]{}, masked[3]{};
            for (int sy = std::max(0, fy); sy < std::min(pose.height, fy + 2); ++sy) {
                const auto* row = pose.first + size_t(sy) * pose.stride;
                for (int sx = std::max(0, fx); sx < std::min(pose.width, fx + 2); ++sx) {
                    const auto& t = row[flipped ? pose.width - 1 - sx : sx];
                    alpha += t.a;
                    const unsigned weighted[3] = {unsigned(t.r) * t.a, unsigned(t.g) * t.a, unsigned(t.b) * t.a};
                    for (unsigned c = 0; c < 3; ++c) {
                        color[c] += weighted[c];
                        masked[c] += weighted[c] * t.team;
                    }
                }
            }
            alpha = (alpha + 2) / 4;
            if (!alpha) continue;
            auto& index = dst[size_t(y) * pitch + x];
            const auto* background = wpe + size_t(index) * 4;
            for (unsigned c = 0; c < 3; ++c) {
                const unsigned foreground = (color[c] + 510) / 1020;
                const unsigned mask = (masked[c] + 130050) / 260100;
                color[c] = foreground - (mask * (255 - tint[c]) + 127) / 255
                        + (unsigned(background[c]) * (255 - alpha) + 127) / 255;
            }
            index = palette.index(color[0], color[1], color[2]);
        }
    }
}

}}} // namespace stardroid::remastered::live
#endif
