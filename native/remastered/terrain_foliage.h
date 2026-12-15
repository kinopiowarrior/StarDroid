#ifndef STARDROID_HD2_TERRAIN_FOLIAGE_H
#define STARDROID_HD2_TERRAIN_FOLIAGE_H

// Included by terrain.h inside the live namespace. The installation supplies
// the decoration catalog and per-megatile candidate masks; no game art is built
// into the application. Placement is a conservative, deterministic CPU policy.
class TerrainFoliage {
    struct Frame {uint16_t x,y;int16_t ox,oy;uint16_t w,h;};
    struct Entry {unsigned stride;uint64_t gpu_identity165=0;std::vector<Texel> atlas;std::vector<Frame> frames;};
    struct Kind {float lo,hi,left,right,top,bottom;unsigned count,fps,entry,first,w,h,spacing;};
    struct Tile {float density;std::array<uint8_t,10> allowed;};
    std::vector<Entry> entries_;
    std::vector<Kind> kinds_;
    std::vector<Tile> tiles_;
    std::vector<Texel> scratch_;
    size_t bytes_=0,last_draws_=0,last_texels_=0;
    static uint16_t u16(const uint8_t* p){return uint16_t(p[0])|(uint16_t(p[1])<<8);}
    static uint32_t u32(const uint8_t* p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);}
    static float f32(const uint8_t* p){const auto bits=u32(p);float v;std::memcpy(&v,&bits,4);if(!std::isfinite(v))throw FormatError("Nonfinite foliage metadata");return v;}
    static uint32_t hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
    static uint32_t placement_seed(uint32_t x, uint32_t y) {
        return hash(x * 0x9e3779b9u ^ y * 0x85ebca6bu);
    }
    // Paper scraps share one spacing rule across all three catalog variants.
    // Keep only local minima of a separate world-space hash (about 1 in 25).
    // Rank every position, including virtual ones past the map edge, so fog,
    // creep, camera movement and resource depletion cannot move nearby scraps.
    static bool paper_site(uint32_t x, uint32_t y, uint32_t seed) {
        const uint32_t rank = hash(seed + 5u);
        for (int dy = -2; dy <= 2; ++dy) {
            for (int dx = -2; dx <= 2; ++dx) {
                if (!dx && !dy) continue;
                if (hash(placement_seed(x + dx, y + dy) + 5u) <= rank) return false;
            }
        }
        return true;
    }
    // The first scenery type occupies the high bit of each .fol mask byte.
    static bool has(const Tile& t,unsigned id){return (t.allowed[id/8] & (0x80u >> (id%8))) != 0;}
    static unsigned animation_frame(const Kind& kind, uint32_t frame, uint32_t seed) {
        // A type with zero FPS uses its placement variant for the entire match.
        // The game animation clock advances 42 ms per simulation frame.
        const uint64_t steps = kind.fps ? uint64_t(frame) * 42u / (1000u / kind.fps) : 0;
        return kind.first + unsigned((hash(seed+1) + steps) % kind.count);
    }
public:
    void release(){
        std::vector<Entry>().swap(entries_);std::vector<Kind>().swap(kinds_);std::vector<Tile>().swap(tiles_);
        std::vector<Texel>().swap(scratch_);bytes_=last_draws_=last_texels_=0;
    }
    bool enabled()const{return !entries_.empty()&&!tiles_.empty();}
    size_t resident_bytes()const{return bytes_+scratch_.capacity()*sizeof(Texel);}
    size_t metadata_bytes133()const{
        size_t bytes=entries_.capacity()*sizeof(Entry)+kinds_.capacity()*sizeof(Kind)+tiles_.capacity()*sizeof(Tile);
        for(const auto& entry:entries_)bytes+=entry.frames.capacity()*sizeof(Frame);
        return bytes;
    }
    void reset_stats(){last_draws_=last_texels_=0;}
    size_t last_draws()const{return last_draws_;}
    size_t last_texels()const{return last_texels_;}
    void load(const std::string& directory,const std::string& name){
        release();
        try{
            const auto catalog=terrain_read(directory+"/tileset/foliage.bin",64u<<10);
            const auto table=terrain_read(directory+"/tileset/"+name+".fol",256u<<10);
            if(catalog.size()!=79*60||table.size()<12||u32(table.data()+4)!=79||u32(table.data()+8)!=10||
               u32(table.data())>16384||table.size()!=12+size_t(u32(table.data()))*14)throw FormatError("Invalid foliage catalog");
            const auto bytes=terrain_read(directory+"/hd2/tileset/foliage.anim",16u<<20);
            if(bytes.size()<4328||std::memcmp(bytes.data(),"ANIM\2\1\0\0",8)||u16(bytes.data()+8)!=1||
               u16(bytes.data()+10)!=3||std::memcmp(bytes.data()+12,"diffuse\0",8))throw FormatError("Invalid foliage animation");
            for(unsigned i=0;i<3;++i){
                const size_t off=u32(bytes.data()+332+i*4);
                if(off<4328||off>bytes.size()-24)throw FormatError("Invalid foliage entry offset");
                const auto* p=bytes.data()+off;const unsigned count=u16(p);const size_t frames=u32(p+8),tex=u32(p+12),size=u32(p+16);
                if(!count||count>256||u16(p+2)!=65535||frames>bytes.size()||size<128||tex>bytes.size()||
                   size>bytes.size()-tex||size_t(count)*16>bytes.size()-frames)throw FormatError("Invalid foliage entry");
                Limits limit;limit.max_dimension=2048;limit.max_decoded_pixels=limit.max_working_pixels=4u<<20;
                const auto image=Anim::decode_dds(std::vector<uint8_t>(bytes.begin()+tex,bytes.begin()+tex+size),limit);
                if(image.width!=u16(p+20)||image.height!=u16(p+22))throw FormatError("Invalid foliage atlas dimensions");
                Entry e;e.stride=image.width;e.gpu_identity165=next_gpu_identity();e.atlas.resize(size_t(image.width)*image.height);
                bytes_+=e.atlas.size()*sizeof(Texel);if(bytes_>(12u<<20))throw FormatError("Foliage atlas budget exceeded");
                for(size_t k=0;k<e.atlas.size();++k){const auto* c=image.rgba.data()+k*4;e.atlas[k]={c[0],c[1],c[2],c[3],0};}
                for(unsigned k=0;k<count;++k){const auto* f=bytes.data()+frames+k*16;
                    Frame crop{u16(f),u16(f+2),int16_t(u16(f+4)),int16_t(u16(f+6)),u16(f+8),u16(f+10)};
                    if(!crop.w||!crop.h||crop.w>256||crop.h>256||crop.ox<0||crop.oy<0||
                       unsigned(crop.x)+crop.w>image.width||unsigned(crop.y)+crop.h>image.height)throw FormatError("Invalid foliage frame");
                    e.frames.push_back(crop);
                }entries_.push_back(std::move(e));
            }
            for(unsigned i=0;i<79;++i){const auto* p=catalog.data()+i*60;
                Kind k{f32(p),f32(p+4),f32(p+12),f32(p+16),f32(p+20),f32(p+24),u32(p+36),unsigned(p[40]),u32(p+44),u32(p+48),u32(p+52)/2,u32(p+56)/2,0};
                const float spacing=std::max(f32(p+28),f32(p+32));
                if(k.lo<=0||k.lo>k.hi||k.hi>1.5f||k.left<0||k.right>1||k.left>k.right||k.top<0||k.bottom>1||k.top>k.bottom||
                   spacing<1||spacing>8||k.entry>=entries_.size()||!k.count||k.first>entries_[k.entry].frames.size()||
                   k.count>entries_[k.entry].frames.size()-k.first||!k.w||!k.h||k.w>256||k.h>256)throw FormatError("Invalid foliage descriptor");
                k.spacing=unsigned(std::ceil(spacing));kinds_.push_back(k);
            }
            for(size_t at=12;at<table.size();at+=14){Tile t;t.density=f32(table.data()+at);
                if(t.density<0||t.density>100)throw FormatError("Invalid foliage density");
                std::copy_n(table.data()+at+4,10,t.allowed.data());tiles_.push_back(t);
            }
        }catch(const std::exception&){release();}
    }
    // query returns an eligible megatile, or -1 for bounds/creep. Do not query
    // live units: scenery never discloses changes under unexplored fog.
    template<class Query>void draw(uint32_t frame,int camera_x,int camera_y,Query query,
              DetailPlane& details,const Palette& palette,const uint8_t* wpe,uint8_t* indexed,size_t pitch,int width,int height){
        last_draws_=last_texels_=0;if(!enabled())return;
        const uint8_t white[3]={255,255,255};
        const int from_x=std::max(0,camera_x/32-5),from_y=std::max(0,camera_y/32-5);
        const int to_x=(camera_x+width)/32+6,to_y=(camera_y+height)/32+6;
        for(int y=from_y;y<to_y;++y)for(int x=from_x;x<to_x;++x){
            const int id=query(x,y);if(id<0||size_t(id)>=tiles_.size())continue;const auto& tile=tiles_[id];
            const uint32_t seed=placement_seed(x,y);
            if(float(seed%10000)>=tile.density*100)continue;
            std::array<unsigned,79> candidates{};unsigned count=0;
            for(unsigned k=0;k<79;++k)if(has(tile,k))candidates[count++]=k;
            if(!count)continue;
            const unsigned kind_id=candidates[hash(seed)%count];const auto& kind=kinds_[kind_id];
            // Per-kind grid spacing keeps large cracks, vegetation and debris
            // from piling up. It does not depend on camera position or game RNG.
            if(unsigned(x)%kind.spacing!=hash(kind_id)%kind.spacing||unsigned(y)%kind.spacing!=hash(kind_id+79)%kind.spacing)continue;
            if(kind_id>=76 && kind_id<=78 && !paper_site(x,y,seed))continue;
            const auto& entry=entries_[kind.entry];const auto& crop=entry.frames[animation_frame(kind,frame,seed)];
            const float scale=kind.lo+(kind.hi-kind.lo)*((hash(seed+2)&65535)/65535.f);
            const int w=std::max(1,int(std::round(crop.w*scale))),h=std::max(1,int(std::round(crop.h*scale)));
            const float jx=kind.left+(kind.right-kind.left)*((hash(seed+3)&65535)/65535.f);
            const float jy=kind.top+(kind.bottom-kind.top)*((hash(seed+4)&65535)/65535.f);
            const int left=x*64+int(jx*64)+int((crop.ox-kind.w*.5f)*scale);
            const int top=y*64+int(jy*64)+int((crop.oy-kind.h*.5f)*scale);
            const int sx=left-camera_x*2,sy=top-camera_y*2;
            if(sx+w+2<=0||sy+h<=0||sx-2>=width*2||sy>=height*2)continue;
            bool eligible=true;
            for(int yy=std::max(0,top/64);yy<=(top+h-1)/64&&eligible;++yy)for(int xx=std::max(0,(left-2)/64);xx<=(left+w+1)/64;++xx){
                const int neighbor=query(xx,yy);if(neighbor<0||size_t(neighbor)>=tiles_.size()||!has(tiles_[neighbor],kind_id)){eligible=false;break;}}
            if(!eligible)continue;
            if(last_draws_>=256||last_texels_+size_t(w+4)*h>(1u<<20))return;
            const bool plant=(kind_id>=49&&kind_id<=58)||kind_id==72||kind_id==73;
            const float sway=plant?std::sin(frame/24.f*1.8f+(seed&255)*.0246f)*1.5f:0.f;
            DrawOptions light;light.flat_terrain_lighting=true;
            if(details.gpu_active()&&current_scene){
                FoliageSurface165 surface;
                surface.atlas=Pose{0,0,int(entry.stride),int(entry.atlas.size()/entry.stride),int(entry.stride),entry.atlas.data(),nullptr,entry.gpu_identity165};
                surface.crop_x=crop.x;surface.crop_y=crop.y;surface.crop_width=crop.w;surface.crop_height=crop.h;
                surface.width=w;surface.height=h;surface.scale=scale;surface.sway=sway;
                const auto* lighting=current_lighting&&current_lighting->enabled?current_lighting:nullptr;
                if(current_scene->draw_foliage165(surface,sx-2,sy,light,lighting)){
                    ++last_draws_;last_texels_+=size_t(w+4)*h;continue;
                }
            }
            scratch_.assign(size_t(w+4)*h,Texel{});
            for(int yy=0;yy<h;++yy){const int shift=int(std::round(sway*(1.f-float(yy)/h)));
                for(int xx=0;xx<w;++xx){const unsigned tx=std::min<unsigned>(crop.w-1,unsigned(xx/scale)),ty=std::min<unsigned>(crop.h-1,unsigned(yy/scale));
                    scratch_[size_t(yy)*(w+4)+xx+2+shift]=entry.atlas[size_t(crop.y+ty)*entry.stride+crop.x+tx];}}
            const Pose pose{sx-2,sy,w+4,h,w+4,scratch_.data()};
            if(!details.draw(pose,0,0,false,white,palette,wpe,indexed,false,light))blit_reduced(pose,0,0,false,white,palette,wpe,indexed,pitch,width,height);
            ++last_draws_;last_texels_+=size_t(w+4)*h;
        }
    }
};
#endif
