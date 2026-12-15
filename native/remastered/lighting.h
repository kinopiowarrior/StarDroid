#ifndef STARDROID_HD2_LIGHTING_H
#define STARDROID_HD2_LIGHTING_H

#include "assets.h"
#include <array>
#include <atomic>
#include <cmath>

namespace stardroid { namespace remastered { namespace live {

inline std::atomic<bool> enhanced_effects{true};

// Optional per-pixel material. Keep the diffuse-only cache compact; effects
// without a bright layer retain their authored, already illuminated colors.
struct MaterialTexel {
    uint8_t bright[3], nx, ny, spec[3], ao, depth, emit[3], alpha;
};
static_assert(sizeof(MaterialTexel)==14,"Material cache accounting must stay exact");
struct LightKey { int32_t x=0,y=0;uint32_t color=0,intensity=0,radius=0; };
struct LightTable {
    std::vector<std::vector<LightKey>> images;
    static LightTable parse(const std::vector<uint8_t>& bytes, bool allow_missing_images = false) {
        LightTable out;
        if(bytes.empty())return out;
        auto word=[&](size_t p)->uint32_t {
            if(p>bytes.size() || bytes.size()-p<4)throw FormatError("Truncated light table");
            return uint32_t(bytes[p]) | uint32_t(bytes[p+1])<<8 | uint32_t(bytes[p+2])<<16 | uint32_t(bytes[p+3])<<24;
        };
        const uint32_t count=word(0);
        if(!count || count>999 || bytes.size()>4u*1024u*1024u || word(4) || word(8))throw FormatError("Invalid light table");
        if(bytes.size()<12+count*4)throw FormatError("Truncated light index");
        out.images.resize(count);
        size_t total=0;
        for(size_t image=0;image<count;++image) {
            const size_t start=word(12+image*4);
            // Cartooned has no emitter entry for images its skin does not own.
            // These zero offsets mean absence, never an offset into the header.
            if (!start && allow_missing_images) continue;
            if(start<12+count*4)throw FormatError("Invalid light offset");
            const uint32_t frames=word(start);
            if(frames>1024 || (total+=frames)>1024u*999u || start+4>bytes.size() || frames>(bytes.size()-start-4)/20)
                throw FormatError("Invalid light frames");
            auto& keys=out.images[image];keys.reserve(frames);
            for(size_t frame=0;frame<frames;++frame) {
                const size_t p=start+4+frame*20;
                LightKey k{int32_t(word(p)),int32_t(word(p+4)),word(p+8),word(p+12),word(p+16)};
                // Corrupt imported data must not produce enormous light bounds.
                if(k.x < -16384 || k.x>16384 || k.y < -16384 || k.y>16384 || k.radius>2048 || k.intensity>4096)
                    throw FormatError("Light value exceeds limit");
                keys.push_back(k);
            }
        }
        return out;
    }
    const LightKey* get(size_t image,size_t frame)const {
        if(image>=images.size() || frame>=images[image].size())return nullptr;
        const auto& k=images[image][frame];return k.intensity && k.radius ? &k : nullptr;
    }
};
struct LightVector {float x,y,z;};
inline LightVector normalize_light(LightVector v) {
    const float inv=1.f/std::sqrt(std::max(0.00001f,v.x*v.x+v.y*v.y+v.z*v.z));
    return {v.x*inv,v.y*inv,v.z*inv};
}
inline float light_dot(LightVector a,LightVector b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float specular_power(float v){v=std::max(0.f,std::min(1.f,v));v*=v;v*=v;v*=v;return v*v;}
struct NormalLighting {LightVector normal;float diffuse;};
inline const NormalLighting& normal_lighting(uint8_t x,uint8_t y,bool flip) {
    // Decode and normalize each normal once, shared by every animation. This
    // avoids repeated normal reconstruction while drawing the frame.
    static const auto table=[] {
        std::vector<NormalLighting> out(65536);
        const auto sun=normalize_light({200.f,50.f,500.f});
        for(unsigned yy=0;yy<256;++yy)for(unsigned xx=0;xx<256;++xx){
            const float nx=float(xx)/127.5f-1.f,ny=float(yy)/127.5f-1.f;
            const auto n=normalize_light({nx,ny,std::sqrt(std::max(0.1f,1.f-nx*nx-ny*ny))});
            const float d=std::max(0.f,light_dot(n,sun));
            out[yy*256+xx]={n,d};
        }
        return out;
    }();
    return table[unsigned(y)*256+(flip?255-x:x)];
}
// LIT stores a percentage. The reference shader applies its 0.6 point multiplier.
inline float authored_light_strength(uint32_t percent) {
    return float(percent) * (0.6f / 100.f);
}
struct PointLight {
    float x,y,radius,r,g,b,intensity;
    std::array<float,257> flat_curve{};
    float radius_squared=0;
};
class LightingFrame {
public:
    struct Cell {std::array<uint16_t,8> ids{};uint8_t count=0;};
private:
    static constexpr size_t light_limit=512,cell_limit=8192;
    // The retail forward shader admits eight lights. Keep eight strongest in
    // each 64-pixel cell instead, so distant effects cannot steal a local light.
    std::vector<Cell> cells;
    std::vector<PointLight> points;
    int columns=0,rows=0,width=0,height=0;
    LightVector base_half{0,0,1};
    // Emitters reuse a few authored radii across units and animation frames.
    // Keep just sixteen geometric falloffs (~16 KiB), with exact intensity
    // scaling per light; do not raise the much larger sprite-cache budgets.
    struct FlatCurve { float radius; std::array<float,257> geometry; uint64_t touched; };
    static constexpr size_t curve_limit=16;
    std::vector<FlatCurve> curve_cache;
    uint64_t curve_tick=0;
    const std::array<float,257>& flat_geometry(float radius) {
        ++curve_tick;
        for(auto& entry:curve_cache)if(entry.radius==radius){entry.touched=curve_tick;return entry.geometry;}
        FlatCurve* entry;
        if(curve_cache.size()<curve_limit){
            if(curve_cache.capacity()<curve_limit)curve_cache.reserve(curve_limit);
            curve_cache.push_back({});entry=&curve_cache.back();
        }else entry=&*std::min_element(curve_cache.begin(),curve_cache.end(),
            [](const auto& a,const auto& b){return a.touched<b.touched;});
        entry->radius=radius;entry->touched=curve_tick;
        const float radius_squared=radius*radius;
        for(unsigned i=0;i<entry->geometry.size();++i){
            const float square=float(i)/256.f*radius_squared;
            entry->geometry[i]=(1.f-std::sqrt(float(i)/256.f))*250.f/std::sqrt(square+62500.f);
        }
        return entry->geometry;
    }
    static float distance_squared_to_rect(const PointLight& p, int left, int top, int right, int bottom) {
        const float dx = p.x - std::clamp(p.x, float(left), float(right));
        const float dy = p.y - std::clamp(p.y, float(top), float(bottom));
        return dx * dx + dy * dy;
    }
    static float importance(const PointLight& p, float distance_squared) {
        return p.intensity * std::max({p.r,p.g,p.b}) * (1.f - std::sqrt(distance_squared) / p.radius);
    }
public:
    bool enabled=true;
    void release() noexcept {
        std::vector<Cell>().swap(cells);
        std::vector<PointLight>().swap(points);
        std::vector<FlatCurve>().swap(curve_cache);curve_tick=0;
        columns=rows=width=height=0;
        base_half={0,0,1};
    }
    size_t resident_bytes133()const{return cells.capacity()*sizeof(Cell)+points.capacity()*sizeof(PointLight)+curve_cache.capacity()*sizeof(FlatCurve);}
    const std::vector<PointLight>& gpu_points() const { return points; }
    const std::vector<Cell>& gpu_cells() const { return cells; }
    int gpu_columns() const { return columns; }
    int gpu_rows() const { return rows; }
    int gpu_width() const { return width; }
    int gpu_height() const { return height; }
    LightVector gpu_base_half() const { return base_half; }
    bool affects(int x,int y)const {
        return enabled && columns && x>=0 && y>=0 && x<width && y<height && cells[size_t(y/64)*columns+x/64].count;
    }
    bool affects_rectangle(int left,int top,int right,int bottom)const {
        if(!enabled || points.empty() || !columns)return false;
        left=std::max(0,left);top=std::max(0,top);
        right=std::min(width,right);bottom=std::min(height,bottom);
        if(left>=right || top>=bottom)return false;
        for(int y=top/64;y<=(bottom-1)/64;++y)
            for(int x=left/64;x<=(right-1)/64;++x)
                if(cells[size_t(y)*columns+x].count)return true;
        return false;
    }
    void reset(int w,int h){
        width=w;height=h;points.clear();
        const auto sun=normalize_light({200.f,50.f,500.f});
        const auto view=normalize_light({w*.5f,h*.25f,1000.f});
        base_half=normalize_light({sun.x+view.x,sun.y+view.y,sun.z+view.z});
        if(w<=0 || h<=0 || w>16384 || h>16384 || uint64_t(w)*h>16u*1024u*1024u){columns=rows=0;cells.clear();return;}
        columns=(w+63)/64;rows=(h+63)/64;
        if(size_t(columns)*rows>cell_limit){columns=rows=0;cells.clear();return;}
        if(cells.capacity()<cell_limit)cells.reserve(cell_limit);
        if(points.capacity()<light_limit)points.reserve(light_limit);
        cells.assign(size_t(columns)*rows,{});
    }
    size_t count()const{return points.size();}
    static constexpr size_t storage_bound(){return light_limit*sizeof(PointLight)+cell_limit*sizeof(Cell)+curve_limit*sizeof(FlatCurve)+65536*sizeof(NormalLighting);}
    void add(PointLight p){
        if(!enabled || !columns || points.size()>=light_limit || p.radius<=0 || p.intensity<=0 || p.radius>4096 || std::abs(p.x)>10000000 || std::abs(p.y)>10000000 || !std::isfinite(p.x+p.y+p.radius+p.intensity))return;
        const int x0=std::max(0,int(std::floor((p.x-p.radius)/64))),y0=std::max(0,int(std::floor((p.y-p.radius)/64)));
        const int x1=std::min(columns-1,int(std::floor((p.x+p.radius)/64))),y1=std::min(rows-1,int(std::floor((p.y+p.radius)/64)));
        p.radius_squared=p.radius*p.radius;
        if(x0>x1 || y0>y1 || distance_squared_to_rect(p,0,0,width,height)>=p.radius_squared)return;
        // Flat terrain dominates the pixel count. Cache its radial Lambert
        // falloff once per light, avoiding two square roots at every tile pixel.
        const auto& geometry=flat_geometry(p.radius);
        for(unsigned i=0;i<p.flat_curve.size();++i)
            p.flat_curve[i]=geometry[i]*p.intensity*.9f;
        const uint16_t id=uint16_t(points.size());points.push_back(p);
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
            const int left = x * 64, top = y * 64;
            const int right = std::min(width, left + 64), bottom = std::min(height, top + 64);
            const float nearest = distance_squared_to_rect(p,left,top,right,bottom);
            if (nearest >= p.radius_squared) continue;
            auto& cell = cells[size_t(y) * columns + x];
            if (cell.count < cell.ids.size()) {
                cell.ids[cell.count++] = id;
                continue;
            }
            // A light near a cell corner may never reach the center. Rank it
            // by its maximum radial contribution anywhere in the visible cell.
            unsigned weakest = 0;
            float weakest_score = importance(p, nearest);
            bool replace = false;
            for (unsigned i = 0; i < cell.count; ++i) {
                const auto& other = points[cell.ids[i]];
                const float score = importance(other, distance_squared_to_rect(other,left,top,right,bottom));
                if (score < weakest_score) {
                    weakest = i;
                    weakest_score = score;
                    replace = true;
                }
            }
            if (replace) cell.ids[weakest] = id;
        }
    }
    void shade(const MaterialTexel* material,bool flip,uint8_t team,const uint8_t* tint,
               int x,int y,uint8_t& red,uint8_t& green,uint8_t& blue,bool terrain=false)const {
        if(!enabled || (!material && (!terrain || !affects(x,y))))return;
        float albedo[3]={float(red),float(green),float(blue)},color[3]={albedo[0],albedo[1],albedo[2]};
        LightVector normal{0,0,1};float ao=1.f,depth=0.f;
        if(material){
            const auto& lighting=normal_lighting(material->nx,material->ny,flip);normal=lighting.normal;
            ao=float(material->ao)/255.f;depth=float(material->depth)*150.f/255.f;
            const float specular=lighting.diffuse>0?specular_power(light_dot(normal,base_half)):0.f;
            for(unsigned c=0;c<3;++c){
                albedo[c]=float(material->bright[c])*(1.f-float(team)*(255-tint[c])/65025.f);
                color[c]=(albedo[c]*lighting.diffuse+material->spec[c]*specular)*ao+material->emit[c];
            }
        }
        if((material || terrain) && columns && x>=0 && y>=0 && x<width && y<height){
            const auto& cell=cells[size_t(y/64)*columns+x/64];
            const bool reflective=material && (material->spec[0] || material->spec[1] || material->spec[2]);
            LightVector view{0,0,1};bool view_ready=false;
            for(unsigned i=0;i<cell.count;++i){
                const auto& p=points[cell.ids[i]];const float dx=p.x-x,dy=y-p.y;
                const float square=dx*dx+dy*dy;
                if(square>=p.radius_squared)continue;
                if(!material) {
                    const float at=square*256.f/p.radius_squared;const unsigned index=unsigned(at);
                    const float strength=p.flat_curve[index]+(p.flat_curve[index+1]-p.flat_curve[index])*(at-index);
                    color[0]+=albedo[0]*p.r*strength;color[1]+=albedo[1]*p.g*strength;color[2]+=albedo[2]*p.b*strength;
                    continue;
                }
                const float distance=std::sqrt(square);
                const auto direction=normalize_light({dx,dy,250.f-depth});
                const float diffuse=std::max(0.f,light_dot(direction,normal));
                if(!diffuse)continue;
                const float falloff=(1.f-distance/p.radius)*p.intensity*0.9f;
                float specular=0.f;
                if(reflective){
                    if(!view_ready){view=normalize_light({width*.5f-x,y-height*.75f,1000.f-depth});view_ready=true;}
                    const auto half=normalize_light({direction.x+view.x,direction.y+view.y,direction.z+view.z});
                    specular=specular_power(light_dot(half,normal));
                }
                const float rgb[3]={p.r,p.g,p.b};
                for(unsigned c=0;c<3;++c)color[c]+=(albedo[c]*diffuse*rgb[c]+(material?material->spec[c]*specular:0.f))*ao*falloff;
            }
        }
        auto byte=[](float v){return uint8_t(std::max(0.f,std::min(255.f,v))+0.5f);};
        red=byte(color[0]);green=byte(color[1]);blue=byte(color[2]);
    }
};
inline thread_local const LightingFrame* current_lighting=nullptr;
struct LightingScope {
    const LightingFrame* previous;
    explicit LightingScope(const LightingFrame* frame):previous(current_lighting){current_lighting=frame;}
    ~LightingScope(){current_lighting=previous;}
};

}}}
#endif
