#ifndef STARDROID_HD2_TERRAIN_H
#define STARDROID_HD2_TERRAIN_H

#include "compositor.h"
#include "star_occlusion162.h"
#include <algorithm>
#include <list>
#include <unordered_map>
#include <cmath>

namespace stardroid { namespace remastered { namespace live {

// HD2 DDS-VR4 contains complete 64x64 megatiles, in the same CV5 order
// consumed by the simulation. It is not the original 8x8 minitile format.
// Keep only the selected tileset open and decode visible tiles into a bounded
// LRU. No entire tileset or installation-sized texture allocation is needed.
class TerrainFile {
public:
    struct Frame { uint32_t offset, size; uint16_t width, height; };
private:
    int fd_ = -1;
    std::vector<Frame> frames_;
    static uint16_t u16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(p[1]) << 8; }
    static uint32_t u32(const uint8_t* p) { return uint32_t(u16(p)) | uint32_t(u16(p+2)) << 16; }
    void read_at(void* data, size_t size, uint64_t offset) const {
        size_t done = 0;
        while (done < size) {
            const ssize_t n = ::pread(fd_, static_cast<uint8_t*>(data)+done, size-done, off_t(offset+done));
            if (n < 0 && errno == EINTR) continue;
            if (n <= 0) throw FormatError("Truncated HD2 terrain");
            done += size_t(n);
        }
    }
public:
    TerrainFile() = default;
    TerrainFile(const TerrainFile&) = delete;
    TerrainFile& operator=(const TerrainFile&) = delete;
    ~TerrainFile() { close(); }
    void close() {
        if (fd_ >= 0) ::close(fd_);
        fd_ = -1;
        std::vector<Frame>().swap(frames_);
    }
    void open(const std::string& path, bool megatiles, bool general = false) {
        close();
        try {
            fd_ = ::open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
            if (fd_ < 0) throw FormatError("Cannot open HD2 terrain");
            struct stat st{};
            if (::fstat(fd_, &st) || !S_ISREG(st.st_mode) || st.st_size < 8 || st.st_size > (64u<<20))
                throw FormatError("Invalid HD2 terrain size");
            uint8_t h[12]; read_at(h, 8, 0);
            const size_t count = u16(h+4);
            if (u32(h) != uint64_t(st.st_size) || u16(h+6) != 0x1002 || !count || count > 16384 || (!general && !megatiles && count != 37))
                throw FormatError("Invalid HD2 terrain header");
            frames_.reserve(count);
            uint64_t at = 8;
            for (size_t i=0; i<count; ++i) {
                if (at + 12 > uint64_t(st.st_size)) throw FormatError("Truncated HD2 terrain frame");
                read_at(h, 12, at);
                const uint16_t w = u16(h+4), height = u16(h+6);
                const uint32_t size = u32(h+8);
                if (u32(h) != 0 || !w || !height || w > (general ? 512 : 64) || height > (general ? 512 : 64) ||
                    (megatiles && (w != 64 || height != 64)) || size < 128 || size > (general ? (1u<<20) : 8192) ||
                    at + 12 + size > uint64_t(st.st_size)) throw FormatError("Invalid HD2 terrain frame");
                frames_.push_back({uint32_t(at+12),size,w,height});
                at += 12 + size;
            }
            if (at != uint64_t(st.st_size)) throw FormatError("Trailing HD2 terrain data");
        } catch (...) { close(); throw; }
    }
    size_t size() const { return frames_.size(); }
    size_t metadata_bytes133() const { return frames_.capacity()*sizeof(Frame); }
    Image decode(size_t id) const {
        if (id >= frames_.size()) throw FormatError("HD2 terrain index out of range");
        const auto& f = frames_[id];
        std::vector<uint8_t> bytes(f.size);
        read_at(bytes.data(), bytes.size(), f.offset);
        Limits limits;
        limits.max_dimension = 512; limits.max_file_bytes = 1u<<20;
        limits.max_decoded_pixels = limits.max_working_pixels = 512*512;
        auto image = Anim::decode_dds(std::move(bytes), limits);
        if (image.width != f.width || image.height != f.height) throw FormatError("HD2 terrain dimensions disagree");
        return image;
    }
};

inline std::vector<uint8_t> terrain_read(const std::string& path, size_t limit) {
    Descriptor f(::open(path.c_str(),O_RDONLY|O_NOFOLLOW|O_CLOEXEC|O_NONBLOCK));
    struct stat st{};
    if(f.fd<0 || ::fstat(f.fd,&st) || !S_ISREG(st.st_mode) || st.st_size<1 || uint64_t(st.st_size)>limit)
        throw FormatError("Invalid terrain effect file");
    std::vector<uint8_t> out(size_t(st.st_size)); size_t done=0;
    while(done<out.size()) {const auto n=::read(f.fd,out.data()+done,out.size()-done);
        if(n<0 && errno==EINTR)continue;
        if(n<=0)throw FormatError("Truncated terrain effect file");
        done+=size_t(n);}
    return out;
}

class TerrainWater {
    TerrainFile masks_,normal_file_[2];
    std::vector<uint16_t> mapping_;
    std::unordered_map<size_t,Image> masks_cache_;
    Image normals_[2][2],noise_;
    std::vector<uint64_t> mask_identities164_,normal_frame_identities164_[2];
    uint64_t normal_identities164_[2][2]{};
    uint64_t noise_identity165_=0;
    std::vector<Texel> scratch_;
    size_t mask_bytes_=0;
    uint32_t normal_tick_=~0u;
    bool ready_=false,heat_=false;
    static uint16_t u16(const uint8_t* p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
    static std::array<float,4> sample(const Image& im,float u,float v,bool wrap=true) {
        float xx=wrap?(u-std::floor(u))*im.width-.5f:std::max(0.f,std::min(float(im.width-1),u));
        float yy=wrap?(v-std::floor(v))*im.height-.5f:std::max(0.f,std::min(float(im.height-1),v));
        const int x=int(std::floor(xx)),y=int(std::floor(yy));const float fx=xx-x,fy=yy-y;
        std::array<float,4> result{};
        for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){
            const int sx=wrap?(x+dx+int(im.width))%int(im.width):std::min(int(im.width)-1,x+dx);
            const int sy=wrap?(y+dy+int(im.height))%int(im.height):std::min(int(im.height)-1,y+dy);
            const auto* c=im.rgba.data()+(size_t(sy)*im.width+sx)*4;const float weight=(dx?fx:1-fx)*(dy?fy:1-fy);
            for(int i=0;i<4;++i)result[i]+=c[i]*weight;
        }return result;
    }
    static std::array<float,3> sample_tile(const Texel* pixels,float x,float y){
        x=std::max(0.f,std::min(63.f,x));y=std::max(0.f,std::min(63.f,y));
        const int ix=int(x),iy=int(y);const float fx=x-ix,fy=y-iy;std::array<float,3> out{};
        for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx){
            const auto& c=pixels[std::min(63,iy+dy)*64+std::min(63,ix+dx)];
            const float w=(dx?fx:1-fx)*(dy?fy:1-fy);out[0]+=c.r*w;out[1]+=c.g*w;out[2]+=c.b*w;
        }return out;
    }
    const Image& prepare_surface164(size_t tile,uint32_t frame) {
        const auto tick=frame/2;
        if(!heat_&&tick!=normal_tick_) {
            for(unsigned i=0;i<2;++i) {
                // The previous look-ahead frame is this tick's first frame.
                // Retaining its identity also retains the immutable GL texture.
                if(normal_identities164_[i][1]&&normal_tick_!=~0u&&tick==normal_tick_+1) {
                    normals_[i][0]=std::move(normals_[i][1]);
                    normal_identities164_[i][0]=normal_identities164_[i][1];
                } else {
                    normals_[i][0]=normal_file_[i].decode(tick%normal_file_[i].size());
                    auto& id=normal_frame_identities164_[i][tick%normal_file_[i].size()];
                    if(!id)id=next_gpu_identity();normal_identities164_[i][0]=id;
                }
                normals_[i][1]=normal_file_[i].decode((tick+1)%normal_file_[i].size());
                auto& id=normal_frame_identities164_[i][(tick+1)%normal_file_[i].size()];
                if(!id)id=next_gpu_identity();normal_identities164_[i][1]=id;
            }
            normal_tick_=tick;
        }
        const auto id=mapping_[tile];auto it=masks_cache_.find(id);
        if(it==masks_cache_.end()) {
            auto mask=masks_.decode(id);
            if(mask.width!=64||mask.height!=64)throw FormatError("Invalid terrain liquid mask dimensions");
            while(mask_bytes_+mask.rgba.size()>(4u<<20)&&!masks_cache_.empty()) {
                auto stale=masks_cache_.begin();mask_bytes_-=stale->second.rgba.size();
                masks_cache_.erase(stale);
            }
            const auto bytes=mask.rgba.size();
            it=masks_cache_.emplace(id,std::move(mask)).first;
            mask_bytes_+=bytes;if(!mask_identities164_[id])mask_identities164_[id]=next_gpu_identity();
        }
        return it->second;
    }
public:
    void release() {
        masks_.close();for(auto& f:normal_file_)f.close();
        std::vector<uint16_t>().swap(mapping_);decltype(masks_cache_)().swap(masks_cache_);
        std::vector<Texel>().swap(scratch_);
        for(auto& field:normals_)for(auto& n:field)n={};
        noise_={};noise_identity165_=0;std::vector<uint64_t>().swap(mask_identities164_);
        for(auto& ids:normal_frame_identities164_)std::vector<uint64_t>().swap(ids);
        for(auto& field:normal_identities164_)for(auto& id:field)id=0;
        mask_bytes_=0;normal_tick_=~0u;ready_=false;heat_=false;
    }
    void load(const std::string& directory,const std::string& name,size_t count) {
        release();
        if(name!="badlands"&&name!="jungle"&&name!="ice"&&name!="twilight"&&name!="ashworld")return;
        try {
            const auto prefix=directory+"/hd2/tileset/"+name;
            const auto map=terrain_read(prefix+".tmsk",128u<<10);
            if(map.size()<8 || std::memcmp(map.data(),"KSMT\1\0",6) || map.size()!=8+size_t(u16(map.data()+6))*4)
                throw FormatError("Invalid HD2 liquid mask table");
            masks_.open(prefix+"_mask.dds.grp",false,true);
            mapping_.resize(count,65535);mask_identities164_.resize(masks_.size());
            for(size_t at=8;at<map.size();at+=4) {
                const auto id=u16(map.data()+at),mask=u16(map.data()+at+2);
                if(id>=count || mask>=masks_.size() || mapping_[id]!=65535)throw FormatError("Invalid HD2 liquid mask index");
                mapping_[id]=mask;
            }
            heat_=name=="ashworld";
            if(heat_){
                // Retail noise is an uncompressed 64x64 RGBA DDS, unlike the
                // BC1/BC3 terrain containers. Accept that precise bounded layout.
                const auto raw=terrain_read(directory+"/hd2/effect/noise.dds",16512);
                auto word=[&](size_t at){return uint32_t(u16(raw.data()+at))|uint32_t(u16(raw.data()+at+2))<<16;};
                if(raw.size()!=16512||std::memcmp(raw.data(),"DDS ",4)||word(4)!=124||word(12)!=64||word(16)!=64||
                   word(20)!=256||word(76)!=32||word(80)!=65||word(84)!=0||word(88)!=32||word(92)!=255||
                   word(96)!=65280||word(100)!=16711680||word(104)!=4278190080u||word(112)!=0)
                    throw FormatError("Invalid heat noise texture");
                noise_.width=noise_.height=64;noise_.rgba.assign(raw.begin()+128,raw.end());
                noise_identity165_=next_gpu_identity();
            }
            else{
                normal_file_[0].open(directory+"/hd2/effect/water_normal_1.dds.grp",false,true);
                normal_file_[1].open(directory+"/hd2/effect/water_normal_2.dds.grp",false,true);
                for(unsigned i=0;i<2;++i)normal_frame_identities164_[i].resize(normal_file_[i].size());
            }
            ready_=true;
        }catch(const std::exception&){release();}
    }
    bool enabled()const{return ready_;}
    bool heat_enabled()const{return ready_&&heat_;}
    size_t resident_bytes133()const{
        size_t bytes=noise_.rgba.capacity()+scratch_.capacity()*sizeof(Texel);
        for(const auto& item:masks_cache_)bytes+=item.second.rgba.capacity();
        for(const auto& field:normals_)for(const auto& image:field)bytes+=image.rgba.capacity();
        return bytes;
    }
    size_t metadata_bytes133()const{
        return mapping_.capacity()*sizeof(uint16_t)+(mask_identities164_.capacity()+
            normal_frame_identities164_[0].capacity()+normal_frame_identities164_[1].capacity())*sizeof(uint64_t)+masks_.metadata_bytes133()+
            normal_file_[0].metadata_bytes133()+normal_file_[1].metadata_bytes133();
    }
    bool prepare164(size_t tile,int world_x,int world_y,uint32_t frame,float camera_ratio,WaterSurface164& out) {
        if(!ready_||tile>=mapping_.size()||mapping_[tile]==65535)return false;
        try {
            out.mask=&prepare_surface164(tile,frame);
            out.mask_identity=mask_identities164_.at(mapping_[tile]);
            out.heat165=heat_;out.noise165=heat_?&noise_:nullptr;
            out.noise_identity165=heat_?noise_identity165_:0;
            for(unsigned i=0;i<2;++i)for(unsigned j=0;j<2;++j) {
                out.normals[i][j]=&normals_[i][j];out.normal_identity[i][j]=normal_identities164_[i][j];
            }
            out.world_x=world_x;out.world_y=world_y;out.frame=frame;out.camera_ratio=camera_ratio;
            return true;
        }catch(const std::exception&){ready_=false;return false;}
    }
    // Retail liquid fields and mask semantics, evaluated on bounded CPU tile
    // crops. Bilinear texels and adjacent normal frames avoid 12Hz stepping.
    const Texel* apply(size_t tile,const Texel* pixels,int world_x,int world_y,
                       int screen_x,int screen_y,int width,int height,uint32_t frame,float camera_ratio=.5f) {
        if(!ready_||tile>=mapping_.size()||mapping_[tile]==65535)return pixels;
        try {
            scratch_.resize(64*64);
            const auto& mask=prepare_surface164(tile,frame);
            const float time=frame/24.0f,fade=(frame&1)*.5f;
            for(int y=0;y<64;++y)for(int x=0;x<64;++x) {
                const size_t p=size_t(y)*64+x;const auto& source=pixels[p];scratch_[p]=source;
                const float amount=mask.rgba[p*4]/255.f;if(amount==0)continue;
                const float wx=float(world_x*2+x),wy=float(world_y*2+y);
                float sx=x,sy=y,spec=0;
                if(heat_){
                    const auto n=sample(noise_,wx/256+std::cos(time/10)*.3f,wy/256+time/10);
                    sx+=std::cos(n[0]/255.f*3.14f+time*.5f)*1.9f;
                    sy+=std::sin(n[1]/255.f*3.14f+time*.5f)*.5f;
                }else{
                    auto field=[&](unsigned i,float u,float v){auto a=sample(normals_[i][0],u,v);const auto b=sample(normals_[i][1],u,v);
                        for(int c=0;c<3;++c)a[c]=(a[c]+(b[c]-a[c])*fade)/127.5f-1;
                        return a;};
                    const auto n1=field(0,wx/256-time/40,wy/256-time/20),n2=field(1,wx/64-time/10,wy/64-time*.09f);
                    float nx=(n1[0]+n2[0]*.6f)*.6f,ny=(n1[1]+n2[1]*.6f)*.6f,nz=n1[2];
                    const float length=std::sqrt(nx*nx+ny*ny+nz*nz);if(length>0){nx/=length;ny/=length;nz/=length;}
                    sx+=nx*1.216f;sy+=ny*1.856f;
                    const float ux=2.f*(screen_x*2+x)/std::max(1,width*2)-1,uy=2.f*(screen_y*2+y)/std::max(1,height*2)-1;
                    const float lx=.1f-.2f*std::max(0.f,std::min(1.f,camera_ratio));
                    const float dx=std::max(0.f,1-std::abs(ux-lx)),dy=std::max(0.f,1-std::abs(uy+.2f));
                    spec=(nx*1.2f+ny+nz)*.2f*dx*dx*dx*dy*255.f;
                }
                const float dest_mask=std::min(amount,sample(mask,sx,sy,false)[0]/255.f);
                const auto displaced=sample_tile(pixels,sx,sy);
                float distortion=dest_mask;
                if(heat_){
                    // A filtered red sample can land on opposite sides of 51 on
                    // CPU and GLES. Interpolate across that one channel step,
                    // preserving the heat strength at every integral value.
                    const float fadeIn=std::clamp(displaced[0]-51.f,0.f,1.f);
                    distortion*=fadeIn*std::min(displaced[0]*2.4f/255.f,1.f);
                }
                auto channel=[&](unsigned a,float b){
                    // The water shader blends both the displaced sample and
                    // the specular term back through the source/destination masks.
                    const float value=heat_?a+(b-a)*distortion:
                        a+(b-a)*distortion*distortion+spec*(amount*(1-distortion)+distortion);
                    return uint8_t(std::max(0.f,std::min(255.f,value)));
                };
                scratch_[p]={channel(source.r,displaced[0]),channel(source.g,displaced[1]),channel(source.b,displaced[2]),source.a,0};
            }
            return scratch_.data();
        }catch(const std::exception&){ready_=false;return pixels;}
    }
};

class TerrainStars {
    struct Star {uint16_t x,y,tx,ty,w,h;uint64_t gpu_identity=0;};
    struct Layer {int width,height,stride;std::vector<Texel> atlas;std::vector<Star> stars;mutable uint64_t gpu_identity=0;};
    mutable std::vector<StarQuad162> batch162_;
    std::vector<Layer> layers_;
    static uint16_t u16(const uint8_t* p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
    static uint32_t u32(const uint8_t* p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);}
public:
    void release(){std::vector<Layer>().swap(layers_);std::vector<StarQuad162>().swap(batch162_);}
    bool enabled()const{return !layers_.empty();}
    size_t resident_bytes133()const{size_t bytes=0;for(const auto& layer:layers_)bytes+=layer.atlas.capacity()*sizeof(Texel);return bytes;}
    size_t metadata_bytes133()const{size_t bytes=layers_.capacity()*sizeof(Layer)+batch162_.capacity()*sizeof(StarQuad162);for(const auto& layer:layers_)bytes+=layer.stars.capacity()*sizeof(Star);return bytes;}
    void load(const std::string& directory) {
        release();
        try {
            const auto bytes=terrain_read(directory+"/hd2/parallax/star.spk",256u<<10);
            if(bytes.size()<48 || u32(bytes.data())!=5 || u32(bytes.data()+4)!=48)throw FormatError("Invalid HD2 starfield");
            TerrainFile textures;textures.open(directory+"/hd2/parallax/star.dds.grp",false,true);
            if(textures.size()!=5)throw FormatError("Invalid HD2 starfield textures");
            size_t at=48;
            for(size_t i=0;i<5;++i) {
                const auto count=u32(bytes.data()+8+i*8);const auto w=u16(bytes.data()+12+i*8),h=u16(bytes.data()+14+i*8);
                if(!w||!h||w>4096||h>4096||count>8192||at+size_t(count)*12>bytes.size())throw FormatError("Invalid HD2 starfield layer");
                const auto image=textures.decode(i);
                Layer layer;layer.width=w;layer.height=h;layer.stride=int(image.width);layer.atlas.resize(size_t(image.width)*image.height);
                for(size_t p=0;p<layer.atlas.size();++p){const auto* c=image.rgba.data()+p*4;layer.atlas[p]={c[0],c[1],c[2],c[3],0};}
                for(size_t p=0;p<count;++p,at+=12) {
                    const auto* s=bytes.data()+at;Star star{u16(s),u16(s+2),u16(s+4),u16(s+6),u16(s+8),u16(s+10)};
                    if(!star.w||!star.h||star.x>=w||star.y>=h||unsigned(star.tx)+star.w>image.width||unsigned(star.ty)+star.h>image.height)
                        throw FormatError("Invalid HD2 starfield crop");
                    star.gpu_identity=next_gpu_identity();
                    layer.stars.push_back(star);
                }
                layers_.push_back(std::move(layer));
            }
            if(at!=bytes.size())throw FormatError("Trailing HD2 starfield data");
        }catch(const std::exception&){release();}
    }
    void draw(int camera_x,int camera_y,DetailPlane& details,const Palette& palette,
              const uint8_t* wpe,uint8_t* indexed,size_t pitch,int width,int height,
              const StarOcclusion162* occlusion=nullptr)const {
        const uint8_t white[3]={255,255,255};
        const bool batch=details.gpu_active()&&current_scene&&current_scene->optimization_test162();
        for(size_t i=0;i<layers_.size();++i) {
            const auto& layer=layers_[i];
            if(batch)batch162_.clear();
            const auto draw_one=[&](int left,int top,int tx,int ty,int sw,int sh,uint64_t identity){
                const Pose pose{left,top,sw,sh,layer.stride,layer.atlas.data()+size_t(ty)*layer.stride+tx,nullptr,identity};
                if(!details.draw(pose,0,0,false,white,palette,wpe,indexed))
                    blit_reduced(pose,0,0,false,white,palette,wpe,indexed,pitch,width,height);
            };
            const auto flush_batch=[&](){
                if(batch162_.empty())return;
                if(!layer.gpu_identity)layer.gpu_identity=next_gpu_identity();
                const Pose atlas{0,0,layer.stride,int(layer.atlas.size()/size_t(layer.stride)),layer.stride,layer.atlas.data(),nullptr,layer.gpu_identity};
                // A false result consumes no pixels; retain exact crop order in
                // the ordinary renderer if this scene cannot batch the atlas.
                if(!current_scene->draw_stars162(atlas,batch162_))for(const auto& q:batch162_)
                    draw_one(q.left,q.top,q.tx,q.ty,q.width,q.height,q.gpu_identity);
                batch162_.clear();
            };
            // Fixed five depth bands scroll independently of simulation state.
            const int shift_x=(camera_x*2/int(2u<<i))%layer.width;
            const int shift_y=(camera_y*2/int(2u<<i))%layer.height;
            for(int oy=-layer.height-shift_y;oy<height*2+layer.height;oy+=layer.height)
                for(int ox=-layer.width-shift_x;ox<width*2+layer.width;ox+=layer.width)
                    for(const auto& star:layer.stars) {
                        const int left=ox+star.x-star.w/2,top=oy+star.y-star.h/2;
                        if(left>=width*2||top>=height*2||left+star.w<=0||top+star.h<=0)continue;
                        if(batch&&occlusion&&occlusion->covered(left,top,star.w,star.h))continue;
                        if(batch) {
                            batch162_.push_back({left,top,star.tx,star.ty,star.w,star.h,star.gpu_identity});
                            // Bound staging even for dense/malformed authored
                            // layouts. Consecutive chunks preserve paint order.
                            if(batch162_.size()==4096)flush_batch();
                        } else draw_one(left,top,star.tx,star.ty,star.w,star.h,star.gpu_identity);
                    }
            if(batch)flush_batch();
        }
    }
};

#include "terrain_foliage.h"

class Terrain {
    struct Cached {
        std::vector<Texel> texels;
        unsigned width, height;
        bool opaque = true, empty_alpha162 = true;
        uint64_t gpu_identity = 0;
        std::list<uint32_t>::iterator recency;
    };
    std::string directory_;
    size_t tileset_ = size_t(-1), bytes_ = 0;
    TerrainFile tiles_, creep_;
    TerrainWater water_;
    TerrainStars stars_;
    StarOcclusion162 star_occlusion162_;
    TerrainFoliage foliage_;
    float camera_ratio_=.5f;
    std::vector<uint8_t> remembered_creep_;
    int creep_viewer_=-2;
    uint32_t animation_frame_=0;
    bool effects_enabled_=false;
    int camera_x_=0,camera_y_=0;
    std::unordered_map<uint32_t, Cached> cache_;
    std::list<uint32_t> recency_;
    std::vector<bool> bad_tiles_, bad_creep_;

    const Cached* get(size_t id, bool creep) {
        const size_t budget=memory_limits133(memory_profile133()).terrain_bytes;
        if(!budget)return nullptr;
        auto& file = creep ? creep_ : tiles_;
        auto& bad = creep ? bad_creep_ : bad_tiles_;
        if (id >= file.size() || bad[id]) return nullptr;
        const uint32_t key = uint32_t(id) | (creep ? 0x10000u : 0);
        auto found = cache_.find(key);
        if (found != cache_.end()) {
            recency_.splice(recency_.begin(), recency_, found->second.recency);
            return &found->second;
        }
        try {
            const auto image = file.decode(id);
            const size_t charge = size_t(image.width) * image.height * sizeof(Texel);
            if(charge>budget)return nullptr;
            while ((bytes_>budget || charge>budget-bytes_) && !recency_.empty()) {
                auto it = cache_.find(recency_.back());
                bytes_ -= it->second.texels.size() * sizeof(Texel);
                cache_.erase(it); recency_.pop_back();
            }
            Cached fresh;
            fresh.gpu_identity = next_gpu_identity();
            fresh.width = image.width; fresh.height = image.height;
            fresh.texels.resize(size_t(image.width) * image.height);
            for (size_t i=0; i<fresh.texels.size(); ++i) {
                const auto* c = image.rgba.data() + i*4;
                fresh.texels[i] = {c[0],c[1],c[2],c[3],0};
                fresh.opaque &= c[3]==255;
                fresh.empty_alpha162 &= c[3]==0;
            }
            recency_.push_front(key); fresh.recency = recency_.begin();
            try { found = cache_.emplace(key, std::move(fresh)).first; }
            catch (...) { recency_.pop_front(); throw; }
            bytes_ += charge;
            return &found->second;
        } catch (const FormatError&) { bad[id] = true; return nullptr; }
          catch (const std::bad_alloc&) { return nullptr; }
    }
public:
    static constexpr const char* names[8] = {"badlands","platform","install","ashworld","jungle","desert","ice","twilight"};
    void release() {
        decltype(cache_)().swap(cache_); decltype(recency_)().swap(recency_); bytes_ = 0;
        std::vector<bool>().swap(bad_tiles_); std::vector<bool>().swap(bad_creep_);
        tiles_.close(); creep_.close(); directory_.clear(); tileset_ = size_t(-1);
        water_.release();
        stars_.release();
        star_occlusion162_=StarOcclusion162{};
        foliage_.release();
        // Texture-mode changes preserve the viewer's last observation. The
        // world restore/seek paths explicitly discard it with other fog data.
        effects_enabled_=false;
    }
    void select(const std::string& directory, size_t tileset) {
        if(memory_profile133()==CLASSIC133){release();return;}
        if (directory == directory_ && tileset == tileset_) return;
        release(); directory_ = directory; tileset_ = tileset;
        if (directory.empty() || tileset >= 8) return;
        const auto prefix = directory + "/hd2/tileset/" + names[tileset];
        try { tiles_.open(prefix + ".dds.vr4", true); bad_tiles_.resize(tiles_.size()); }
        catch (const std::exception&) { tiles_.close(); }
        try { creep_.open(prefix + ".dds.grp", false); bad_creep_.resize(creep_.size()); }
        catch (const std::exception&) { creep_.close(); }
        if(tiles_.size())water_.load(directory,names[tileset],tiles_.size());
        if(tiles_.size()&&tileset==1)stars_.load(directory);
        if(tiles_.size())foliage_.load(directory,names[tileset]);
    }
    void begin_frame(uint32_t frame,int camera_x,int camera_y,int map_width=0){
        star_occlusion162_.clear();
        if(frame<animation_frame_)clear_observations();
        animation_frame_=frame;camera_x_=camera_x;camera_y_=camera_y;
        camera_ratio_=map_width>0?float(camera_x)/map_width:.5f;effects_enabled_=enhanced_effects.load(std::memory_order_relaxed);
    }
    void clear_observations(){std::vector<uint8_t>().swap(remembered_creep_);creep_viewer_=-2;}
    // Scenery eligibility must not reveal unseen creep expansion or retreat
    // through neighboring decoration changes. Unknown cells start as clear;
    // only a currently visible observation may replace the remembered value.
    bool observed_creep(size_t index,size_t count,int viewer,bool visible,bool current){
        if(viewer<0)return current;
        if(index>=count||count>(1u<<20))return false;
        try{
            if(creep_viewer_!=viewer||remembered_creep_.size()!=count){remembered_creep_.assign(count,0);creep_viewer_=viewer;}
            if(visible)remembered_creep_[index]=uint8_t(current);
            return remembered_creep_[index]!=0;
        }catch(const std::bad_alloc&){return visible&&current;}
    }
    bool water_enabled()const{return water_.enabled();}
    bool stars_enabled()const{return stars_.enabled();}
    bool heat_enabled()const{return water_.heat_enabled();}
    bool foliage_effects_active198()const{return effects_enabled_;}
    bool foliage_enabled()const{return foliage_.enabled();}
    size_t foliage_resident_bytes()const{return foliage_.resident_bytes();}
    size_t foliage_last_draws()const{return foliage_.last_draws();}
    size_t foliage_last_texels()const{return foliage_.last_texels();}
    template<class Query>void draw_foliage(Query query,DetailPlane& details,const Palette& palette,const uint8_t* wpe,uint8_t* indexed,size_t pitch,int width,int height){
        foliage_.reset_stats();
        if(effects_enabled_)foliage_.draw(animation_frame_,camera_x_,camera_y_,query,details,palette,wpe,indexed,pitch,width,height);
    }
    bool begin_star_occlusion162(int width,int height) {
        star_occlusion162_.clear();
        if(!stars_.enabled()||!current_scene||!current_scene->optimization_test162())return false;
        try {star_occlusion162_.begin(camera_x_,camera_y_,width,height);}
        catch(const std::bad_alloc&){star_occlusion162_.clear();}
        return star_occlusion162_.active();
    }
    void star_opaque_tile162(size_t id,int tile_x,int tile_y) {
        if(!star_occlusion162_.active())return;
        const auto* tile=get(id,false);
        if(tile&&tile->opaque&&tile->width==64&&tile->height==64)
            star_occlusion162_.mark_opaque_tile(tile_x,tile_y);
    }
    void draw_stars(DetailPlane& details,const Palette& palette,const uint8_t* wpe,uint8_t* indexed,size_t pitch,int width,int height)const {
        stars_.draw(camera_x_,camera_y_,details,palette,wpe,indexed,pitch,width,height,&star_occlusion162_);
    }
    size_t resident_bytes() const { return bytes_; }
    struct MemoryStats133 {
        size_t decoded_bytes,tile_bytes,water_bytes,stars_bytes,foliage_bytes;
        size_t metadata_bytes,observation_bytes,cache_limit;
    };
    MemoryStats133 memory_stats133()const{
        const size_t water=water_.resident_bytes133(),stars=stars_.resident_bytes133(),foliage=foliage_.resident_bytes();
        const size_t metadata=tiles_.metadata_bytes133()+creep_.metadata_bytes133()+
            water_.metadata_bytes133()+stars_.metadata_bytes133()+foliage_.metadata_bytes133()+
            (bad_tiles_.capacity()+bad_creep_.capacity()+7)/8;
        return {bytes_+water+stars+foliage,bytes_,water,stars,foliage,metadata,
            remembered_creep_.capacity()+star_occlusion162_.bytes(),memory_limits133(memory_profile133()).terrain_bytes};
    }
    size_t tile_count() const { return tiles_.size(); }
    // Fast path for the engine's deferred Classic underlay. Only a fully
    // visible, opaque 32px base tile may omit its Classic rasterization. Any
    // unsupported effect or missing/transparent art consumes no pixels here.
    bool draw_opaque_base165(size_t id,int x,int y,DetailPlane& details,const Palette&,
                             const uint8_t*,uint8_t*,size_t,int width,int height) {
        if(!details.gpu_active()||!current_scene||x<0||y<0||int64_t(x)+32>width||
           int64_t(y)+32>height||details.hidden_by_hud(y+31))return false;
        const auto* tile=get(id,false);
        if(!tile||!tile->opaque||tile->width!=64||tile->height!=64)return false;
        const Pose base{0,0,64,64,64,tile->texels.data(),nullptr,tile->gpu_identity};
        DrawOptions options;options.flat_terrain_lighting=true;options.opaque_terrain=true;
        const auto* lighting=current_lighting&&current_lighting->enabled?current_lighting:nullptr;
        if(effects_enabled_){
            WaterSurface164 water;
            if(water_.prepare164(id,camera_x_+x,camera_y_+y,animation_frame_,camera_ratio_,water))
                return current_scene->draw_water164(base,x,y,water,options,lighting);
        }
        const uint8_t white[3]={255,255,255};
        return current_scene->draw(base,x,y,false,white,false,options,lighting);
    }
    // Creep crops retain the classic GRP offsets. Clamp to the owning 32px tile
    // because HD art can include an extra padding row at a cropped edge.
    bool draw(size_t id, bool creep, int x, int y, int crop_width, int crop_height,
              DetailPlane& details, const Palette& palette, const uint8_t* wpe,
              uint8_t* indexed, size_t pitch, int width, int height) {
        // ui::draw_tiles already drew the Classic base here. Do not decode,
        // animate or reduce an HD overlay wholly hidden by Android's HUD.
        // Returning false also lets the caller draw a hidden Classic creep edge.
        if(details.hidden_by_hud(y)) return false;
        const auto* tile = get(id, creep);
        if (!tile) {
            // A classic fallback tile must cover the starfield too. Creep
            // fallback instead lets the classic alpha spans retire coverage.
            if(!creep) {
                const int left=std::max(0,x),right=std::min(width,x+crop_width);
                if(right>left)for(int row=std::max(0,y);row<std::min(height,y+crop_height);++row)
                    details.retire_xy(left,row,size_t(right-left));
            }
            return false;
        }
        // A transparent tile contributes no samples. Keep pending Classic
        // underlay writes and star coverage intact; water/heat preserve alpha.
        if(tile->empty_alpha162&&details.gpu_active()&&current_scene&&current_scene->optimization_test162())return true;
        if(effects_enabled_&&!creep&&tile->width==64&&tile->height==64&&details.gpu_active()&&current_scene) {
            WaterSurface164 water;
            if(water_.prepare164(id,camera_x_+x,camera_y_+y,animation_frame_,camera_ratio_,water)) {
                const Pose base{0,0,std::min(64,crop_width*2),std::min(64,crop_height*2),64,tile->texels.data(),nullptr,tile->gpu_identity};
                DrawOptions light;light.flat_terrain_lighting=true;
                light.opaque_terrain=tile->opaque&&base.width==64&&base.height==64;
                const auto* lighting=current_lighting&&current_lighting->enabled?current_lighting:nullptr;
                if(current_scene->draw_water164(base,x,y,water,light,lighting))return true;
            }
        }
        const auto* texels=(effects_enabled_&&!creep&&tile->width==64&&tile->height==64) ?
            water_.apply(id,tile->texels.data(),camera_x_+x,camera_y_+y,x,y,width,height,animation_frame_,camera_ratio_):tile->texels.data();
        const Pose pose{0,0,std::min(int(tile->width),crop_width*2),std::min(int(tile->height),crop_height*2),int(tile->width),texels,nullptr,
            texels==tile->texels.data()?tile->gpu_identity:0};
        const uint8_t white[3] = {255,255,255};
        DrawOptions light;light.flat_terrain_lighting=true;
        light.opaque_terrain=tile->opaque && !creep && pose.width==64 && pose.height==64;
        if (!details.draw(pose,x,y,false,white,palette,wpe,indexed,false,light))
            blit_reduced(pose,x,y,false,white,palette,wpe,indexed,pitch,width,height);
        return true;
    }
};

}}}
#endif
