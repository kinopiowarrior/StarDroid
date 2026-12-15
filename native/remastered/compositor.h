#ifndef STARDROID_HD2_COMPOSITOR_H
#define STARDROID_HD2_COMPOSITOR_H

#include "gpu_scene.h"
#include "indexed_fallback165.h"
#include <cstring>

namespace stardroid { namespace remastered { namespace live {

// Java clips the battlefield at NativeHud.WORLD_BOTTOM (376 / 480).
// Keep a partially visible row plus the adjacent bilinear sampling row.
// Height and camera inset are rounded separately during pinch zoom; subtracting
// the inset can clip too early. This never changes camera/input dimensions.
inline int hud_visible_rows(int logical_height, bool hud) {
    return !hud ? logical_height : std::min(logical_height, int((int64_t(logical_height)*376+479)/480)+1);
}

// Average four final RGBA samples with exact round-to-nearest integer math.
// memcpy accepts unaligned byte storage; alternate 16-bit lanes cannot carry
// into each other (4*255+2 <= 1022). Byte order is preserved on either endian.
inline uint32_t box_rgba4(const uint8_t* samples) {
    uint32_t p[4]; std::memcpy(p,samples,sizeof(p));
    constexpr uint32_t lanes=0x00ff00ffu;
    const uint32_t even=(p[0]&lanes)+(p[1]&lanes)+(p[2]&lanes)+(p[3]&lanes)+0x00020002u;
    const uint32_t odd=((p[0]>>8)&lanes)+((p[1]>>8)&lanes)+((p[2]>>8)&lanes)+((p[3]>>8)&lanes)+0x00020002u;
    return ((even>>2)&lanes)|(((odd>>2)&lanes)<<8);
}

// Scale eight independent byte channels with exact (channel * light + 15) / 31.
// Four 16-bit lanes fit products up to 255*31; the masked reciprocal shifts
// never carry between lanes. memcpy keeps unaligned storage and byte order safe.
inline uint64_t fog_rgba8(uint64_t bytes,unsigned light) {
    constexpr uint64_t bytes_mask=0x00ff00ff00ff00ffull;
    auto lanes=[&](uint64_t values) {
        values=values*light+0x0010001000100010ull;
        values+=(values>>5)&0x07ff07ff07ff07ffull;
        values+=(values>>10)&0x003f003f003f003full;
        return (values>>5)&bytes_mask;
    };
    return lanes(bytes&bytes_mask)|(lanes((bytes>>8)&bytes_mask)<<8);
}

// The indexed plane stays authoritative for classic drawing. Only logical
// pixels covered by an imported body need four independent full-color samples.
// Keep small contiguous blocks indexed by framebuffer offset, so even an
// identical-color foreground write clears coverage without comparing colors.
class DetailPlane {
    using Color = std::array<uint8_t, 4>;
    using Quad = std::array<Color, 4>;
    struct Block {
        uint32_t live = 0;
        size_t key = 0;
        std::array<Quad, 32> quads;
    };
    // Full HD terrain can cover every logical pixel at the largest permitted
    // viewport (4 Mi pixels). Allocate lazily, bounded independently of sprites.
    static constexpr size_t max_blocks = (72u << 20) / sizeof(Block);
    std::vector<uint32_t> slots;
    std::vector<Block> blocks;
    size_t used = 0, pitch = 0, extent = 0;
    const uint8_t* base = nullptr;
    int width = 0, height = 0, draw_height = 0;
    std::vector<Color> refract_background;
    bool block_growth_failed = false;
    SceneSink* scene = nullptr;
    bool scene_hd = false;
    IndexedFallback165 indexed_fallback165;

    void forget() noexcept {
        indexed_fallback165.reset();
        for (size_t i = 0; i < used; ++i) slots[blocks[i].key] = 0;
        used = 0;
        base = nullptr;
        scene = nullptr;
        scene_hd = false;
    }
    Quad* covered(size_t offset) {
        const uint32_t slot = slots[offset >> 5];
        if (!slot) return nullptr;
        auto& block = blocks[slot - 1];
        const unsigned i = offset & 31;
        return (block.live & (uint32_t(1) << i)) ? &block.quads[i] : nullptr;
    }
    Block& acquire_block(size_t key) {
        uint32_t& slot = slots[key];
        if (!slot) {
            if (used == max_blocks) throw std::bad_alloc();
            if (used == blocks.size()) {
                if (used == blocks.capacity()) blocks.reserve(std::min({max_blocks,slots.size(),std::max(size_t(4),used*2)}));
                blocks.emplace_back();
            }
            blocks[used].key = key;
            blocks[used].live = 0;
            slot = uint32_t(++used);
        }
        return blocks[slot - 1];
    }
    Quad& acquire(size_t offset, const uint8_t* background) {
        Block& block = acquire_block(offset >> 5);
        const unsigned i = offset & 31;
        const uint32_t bit = uint32_t(1) << i;
        Quad& q = block.quads[i];
        if (!(block.live & bit)) {
            block.live |= bit;
            q.fill(Color{background[0], background[1], background[2], 255});
        }
        return q;
    }
    bool needs_blocks(int left,int top,int right,int bottom)const {
        for(int y=top/2;y<(bottom+1)/2;++y) {
            const size_t first=(size_t(y)*pitch+left/2)>>5;
            const size_t last=(size_t(y)*pitch+(right-1)/2)>>5;
            for(size_t key=first;key<=last;++key)if(!slots[key])return true;
        }
        return false;
    }
    void retire_pose(const Pose& pose,int cx,int cy,bool flip,const uint8_t* tint,bool material_alpha) {
        // This path never allocates: it is also used while handling bad_alloc.
        for_each_texel(pose,cx,cy,flip,tint,width*2,draw_height*2,
            [&](int dx,int dy,uint8_t,uint8_t,uint8_t,uint8_t){
                retire(base+size_t(dy/2)*pitch+dx/2);
            },material_alpha);
    }
    void draw_opaque_terrain(const Pose& pose,int cx,int cy,const Palette& palette,
                             const uint8_t* wpe,uint8_t* indexed,const LightingFrame* lighting) {
        const int x0=int(std::max<int64_t>(0,cx)),y0=int(std::max<int64_t>(0,cy));
        const int x1=int(std::min<int64_t>(width,int64_t(cx)+pose.width/2));
        const int y1=int(std::min<int64_t>(draw_height,int64_t(cy)+pose.height/2));
        const uint8_t white[3]={255,255,255};
        for(int y=y0;y<y1;++y) for(int x=x0;x<x1;) {
            const size_t offset=size_t(y)*pitch+x;
            const unsigned first=unsigned(offset&31);
            const unsigned count=std::min(unsigned(x1-x),32u-first);
            auto& block=acquire_block(offset>>5);
            // Opaque terrain replaces every sample. Acquire each contiguous
            // block once, and skip filling quads with the background that is
            // immediately overwritten. Keep the same per-sample lighting and
            // indexed box average for later Classic effects.
            block.live|=(0xffffffffu>>(32-count))<<first;
            for(unsigned n=0;n<count;++n,++x) {
                const auto* top=pose.first+size_t((y-cy)*2)*pose.stride+(x-cx)*2;
                const auto* bottom=top+pose.stride;
                auto& quad=block.quads[first+n];
                quad[0]={top[0].r,top[0].g,top[0].b,255};
                quad[1]={top[1].r,top[1].g,top[1].b,255};
                quad[2]={bottom[0].r,bottom[0].g,bottom[0].b,255};
                quad[3]={bottom[1].r,bottom[1].g,bottom[1].b,255};
                if(lighting)for(unsigned i=0;i<4;++i)lighting->shade(nullptr,false,0,white,
                    x*2+int(i&1),y*2+int(i>>1),quad[i][0],quad[i][1],quad[i][2],true);
                const unsigned red=unsigned(quad[0][0])+quad[1][0]+quad[2][0]+quad[3][0];
                const unsigned green=unsigned(quad[0][1])+quad[1][1]+quad[2][1]+quad[3][1];
                const unsigned blue=unsigned(quad[0][2])+quad[1][2]+quad[2][2]+quad[3][2];
                indexed[offset+n]=palette.index((red+2)/4,(green+2)/4,(blue+2)/4);
            }
        }
    }
public:
    struct MemoryStats133 {size_t block_bytes,slot_bytes,refraction_bytes,total_bytes,indexed_fallback_bytes;};
    MemoryStats133 memory_stats133()const{
        const size_t b=blocks.capacity()*sizeof(Block),s=slots.capacity()*sizeof(uint32_t),r=refract_background.capacity()*sizeof(Color);
        const size_t fallback=indexed_fallback165.memory_bytes();
        return {b,s,r,b+s+r+fallback,fallback};
    }
    void release() noexcept {
        forget();
        indexed_fallback165.release();
        std::vector<Block>().swap(blocks);
        std::vector<uint32_t>().swap(slots);
        std::vector<Color>().swap(refract_background);
    }
    bool begin(bool enable, uint8_t* indexed, size_t stride, int w, int h, int visible_height = -1,
               const uint8_t* wpe = nullptr) {
        forget();
        block_growth_failed=false;
        if (!indexed || w <= 0 || h <= 0 || stride < size_t(w) || stride > (4u << 20) / size_t(h)) {
            if (!slots.empty() || !blocks.empty()) release();
            return false;
        }
        pitch = stride;
        width = w; height = h;
        draw_height = visible_height < 0 ? h : std::max(0,std::min(h, visible_height));
        if(current_scene && wpe && current_scene->begin(indexed,stride,w,h,draw_height,wpe,enable)) {
            // The GPU owns the HD target now; release the previous CPU quads
            // instead of keeping two viewport-sized composition stores alive.
            std::vector<Block>().swap(blocks);
            std::vector<uint32_t>().swap(slots);
            std::vector<Color>().swap(refract_background);
            scene=current_scene;
            scene_hd=enable;
            if(!enable)indexed_fallback165.release();
            base=indexed;
            extent=pitch*size_t(h);
            return true;
        }
        if(!enable) {
            release();
            return false;
        }
        indexed_fallback165.release();
        extent = pitch * size_t(draw_height);
        try { slots.resize((extent + 31) / 32, 0); }
        catch (const std::bad_alloc&) { release(); return false; }
        base = indexed;
        return true;
    }
    bool active() const { return base != nullptr; }
    bool gpu_active() const { return scene != nullptr; }
    bool configure_indexed165(int camera_x,int camera_y,void* context,IndexedFallback165::Raster raster) {
        return scene&&scene_hd&&indexed_fallback165.configure(const_cast<uint8_t*>(base),pitch,width,height,
            camera_x,camera_y,context,raster);
    }
    bool can_defer_underlay165(int x,int y) const {return scene&&scene_hd&&indexed_fallback165.can_defer(x,y);}
    void defer_underlay165(size_t tile,int x,int y) {indexed_fallback165.defer(tile,x,y);}
    void resolve_indexed165(int left,int top,int right,int bottom) {indexed_fallback165.resolve(left,top,right,bottom);}
    IndexedFallback165::Statistics indexed_statistics165() const {return indexed_fallback165.statistics();}
    bool fog_grid165(const FogGrid165& grid) {
        if(scene&&scene->classic_active169())return scene->fog_grid165(grid);
        if(!scene||!scene_hd||!indexed_fallback165.prepare_fog(grid)||!scene->fog_grid165(grid))return false;
        indexed_fallback165.activate_fog();
        return true;
    }
    // The classic terrain underlay already fills rows hidden by the HUD.
    bool hidden_by_hud(int top) const { return active() && top >= draw_height; }

    // A horizontal indexed write can also target GRP scratch, minimap data or
    // a clipped span. Only writes inside the currently observed plane matter.
    void retire(const uint8_t* dest, size_t count = 1) {
        if ((!used && !scene) || !count) return;
        const uintptr_t offset = reinterpret_cast<uintptr_t>(dest) - reinterpret_cast<uintptr_t>(base);
        if (offset >= extent) return;
        if(scene) {
            count=std::min(count,extent-size_t(offset));
            indexed_fallback165.resolve_span(size_t(offset),count);
            scene->retire(size_t(offset),count);return;
        }
        size_t at = offset;
        const size_t end = at + std::min(count, extent - at);
        while (at < end) {
            const unsigned first = at & 31;
            const unsigned n = unsigned(std::min(end-at, size_t(32-first)));
            const uint32_t slot = slots[at >> 5];
            if (slot) blocks[slot - 1].live &= ~((0xffffffffu >> (32 - n)) << first);
            at += n;
        }
    }
    void retire_xy(int x, int y, size_t count = 1) {
        if ((used || scene) && x >= 0 && y >= 0 && x < width && y < height) retire(base + size_t(y)*pitch+x, std::min(count,size_t(width-x)));
    }
    void underlay(const uint8_t* dest,size_t count) {
        if(!scene || !count)return;
        const uintptr_t offset=reinterpret_cast<uintptr_t>(dest)-reinterpret_cast<uintptr_t>(base);
        if(offset<extent)scene->underlay(size_t(offset),std::min(count,extent-size_t(offset)));
    }
    void begin_fog() { if(scene)scene->begin_fog(); }
    void end_fog(const uint8_t* dark) { if(scene)scene->end_fog(dark); }
    void finish_gpu() { if(scene)scene->flush(); }
    bool sync_indexed(int left,int top,int right,int bottom,const Palette& palette) {
        if(!scene || (!scene_hd&&!scene->classic_active169()))return true;
        left=std::max(0,left);top=std::max(0,top);right=std::min(width,right);bottom=std::min(height,bottom);
        indexed_fallback165.resolve(left,top,right,bottom);
        return left>=right || top>=bottom || scene->sync_indexed(left,top,right,bottom,palette);
    }
    void rgba_rect(int left,int top,int right,int bottom,uint32_t color) {
        if(scene && left<right && top<bottom)scene->rgba_rect(left,top,right,bottom,color);
    }
    void fog(int x, int y, int light) {
        if(scene) {if(x>=0&&y>=0&&x<width&&y<height)scene->fog(x,y,unsigned(std::max(0,std::min(31,light))));return;}
        if (!used || x < 0 || y < 0 || x >= width || y >= draw_height) return;
        const size_t offset = size_t(y)*pitch+x;
        auto* q = covered(offset);
        if (!q) return;
        if (light <= 0) { retire(base+offset); return; }
        if (light >= 31) return;
        for(unsigned pair=0;pair<2;++pair) {
            uint64_t bytes;std::memcpy(&bytes,q->data()+pair*2,sizeof(bytes));
            bytes=fog_rgba8(bytes,unsigned(light));
            std::memcpy(q->data()+pair*2,&bytes,sizeof(bytes));
        }
        for(auto& color:*q)color[3]=255;
    }
    bool draw(const Pose& pose, int cx, int cy, bool flip, const uint8_t* tint,
              const Palette& palette, const uint8_t* wpe, uint8_t* indexed, bool shadow = false,
              DrawOptions options = {}) {
        if (!active()) return false;
        if(pose.empty() || pose.width<=0 || pose.height<=0 || options.opacity==0)return true;
        if(options.effect==SpriteEffect::Warp && (!options.warp_texture179 || options.warp_texture179->empty() ||
            options.warp_texture179->width<=0 || options.warp_texture179->height<=0))return false;
        if(scene) {
            const auto* lighting=!shadow&&!options.unlit180&&current_lighting&&current_lighting->enabled?current_lighting:nullptr;
            if(scene->draw(pose,cx,cy,flip,tint,shadow,options,lighting))return true;
            // A recoverable unsupported pose can use the same palette fallback
            // as CPU mode without reading stale pre-HD background indices.
            const int64_t left=int64_t(cx)*2+(flip?-int64_t(pose.left)-pose.width:pose.left);
            const int64_t top=int64_t(cy)*2+pose.top;
            const int x0=int(std::max<int64_t>(0,std::min<int64_t>(width,left/2-1)));
            const int y0=int(std::max<int64_t>(0,std::min<int64_t>(height,top/2-1)));
            const int x1=int(std::max<int64_t>(0,std::min<int64_t>(width,(left+pose.width+1)/2+1)));
            const int y1=int(std::max<int64_t>(0,std::min<int64_t>(height,(top+pose.height+1)/2+1)));
            sync_indexed(x0,y0,x1,y1,palette);
            retire_pose(pose,cx,cy,flip,tint,lighting&&pose.material);
            return false;
        }
        const int64_t left=int64_t(cx)*2+(flip?-int64_t(pose.left)-pose.width:pose.left);
        const int64_t top=int64_t(cy)*2+pose.top;
        // Android never displays this band. Keep its indexed canvas complete
        // without allocating or shading HD samples hidden by the opaque HUD.
        // Lights are collected before clipping, so their visible influence stays.
        if(!options.opaque_terrain && draw_height < height && top + pose.height > int64_t(draw_height)*2)
            blit_reduced(pose,cx,cy-draw_height,flip,tint,palette,wpe,
                indexed+size_t(draw_height)*pitch,pitch,width,height-draw_height);
        if(left>=width*2 || top>=draw_height*2 || left+pose.width<=0 || top+pose.height<=0)return true;
        const auto* lighting=!shadow && !options.unlit180 && options.effect!=SpriteEffect::Warp && options.effect!=SpriteEffect::Brighten
            && current_lighting && current_lighting->enabled?current_lighting:nullptr;
        const bool material_lighting=lighting && pose.material;
        const int visible_left=int(std::max<int64_t>(0,left)),visible_top=int(std::max<int64_t>(0,top));
        const int visible_right=int(std::min<int64_t>(width*2,left+pose.width));
        const int visible_bottom=int(std::min<int64_t>(draw_height*2,top+pose.height));
        if(block_growth_failed && needs_blocks(visible_left,visible_top,visible_right,visible_bottom)) {
            retire_pose(pose,cx,cy,flip,tint,material_lighting);
            return false;
        }
        const bool flat_lighting=lighting && options.flat_terrain_lighting && lighting->affects_rectangle(
            visible_left,visible_top,visible_right,visible_bottom);
        int x0 = width, y0 = draw_height, x1 = -1, y1 = -1;
        try {
            // A complete opaque terrain quad owns all four samples. Avoid the
            // sprite/effect path's four lookups and second indexed pass.
            if(options.opaque_terrain && !shadow && !flip && !pose.material &&
               options.effect==SpriteEffect::Normal && options.opacity>=255 &&
               pose.left==0 && pose.top==0 && pose.width==64 && pose.height==64 && pose.stride==64 &&
               left>=0 && top>=0 && left+pose.width<=width*2 && top+pose.height<=draw_height*2) {
                draw_opaque_terrain(pose,cx,cy,palette,wpe,indexed,flat_lighting?lighting:nullptr);
                return true;
            }
            // Cloak reads a snapshot, so overlapping pixels cannot feed the
            // distortion back into itself and the result is draw-order stable.
            int rx0=0, ry0=0, rw=0, rh=0;
            if (options.effect == SpriteEffect::Cloak) {
                const int64_t left = int64_t(cx)*2 + (flip ? -int64_t(pose.left)-pose.width : pose.left);
                const int64_t top = int64_t(cy)*2 + pose.top;
                rx0 = int(std::max<int64_t>(0, std::min<int64_t>(width*2,left)));
                ry0 = int(std::max<int64_t>(0, std::min<int64_t>(draw_height*2,top)));
                rw = int(std::max<int64_t>(0,std::min<int64_t>(width*2,left+pose.width+8)-rx0));
                rh = int(std::max<int64_t>(0,std::min<int64_t>(draw_height*2,top+pose.height)-ry0));
                refract_background.resize(size_t(rw)*rh);
                for(int sy=0;sy<rh;++sy) for(int sx=0;sx<rw;++sx) {
                    int dx=rx0+sx,dy=ry0+sy;size_t offset=size_t(dy/2)*pitch+dx/2;
                    auto* q=covered(offset);
                    const auto* bg=wpe+size_t(indexed[offset])*4;
                    refract_background[size_t(sy)*rw+sx]=q?(*q)[((dy&1)<<1)|(dx&1)]:Color{bg[0],bg[1],bg[2],255};
                }
            }
            for_each_texel(pose, cx, cy, flip, tint, width*2, draw_height*2,
                [&](int dx, int dy, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
                    if (material_lighting || flat_lighting) {
                        const int left=cx*2+(flip?-pose.left-pose.width:pose.left),top=cy*2+pose.top;
                        const int sx=flip?pose.width-1-(dx-left):dx-left;
                        const size_t at=size_t(dy-top)*pose.stride+sx;
                        lighting->shade(pose.material?pose.material+at:nullptr,flip,pose.first[at].team,
                            tint,dx,dy,r,g,b,options.flat_terrain_lighting);
                    }
                    if (shadow) {
                        // Modifier 10 uses coverage only. Full silhouette opacity
                        // darkens the destination by 47% (classic dark.pcx row 18).
                        a = uint8_t((unsigned(a) * 120 + 127) / 255);
                        if (!a) return;
                        r = g = b = 0;
                    }
                    a = uint8_t((unsigned(a)*std::min(255u,options.opacity)+127)/255);
                    if (!a) return;
                    if (options.effect == SpriteEffect::Solid) {
                        r=options.solid[0];g=options.solid[1];b=options.solid[2];
                    } else if (options.effect == SpriteEffect::Brighten) {
                        r=g=b=255;
                    } else if (options.effect == SpriteEffect::Warp) {
                        // Both poses share the authored image anchor. Their cropped
                        // top-left corners differ; aligning those loses the map
                        // center on small buildings (especially Cartooned).
                        // The map keeps its physical scale and is not mirrored.
                        const auto& map=*options.warp_texture179;
                        const int tx=std::max(0,std::min(map.width-1,int(int64_t(dx)-int64_t(cx)*2-map.left)));
                        const int ty=std::max(0,std::min(map.height-1,int(int64_t(dy)-int64_t(cy)*2-map.top)));
                        const auto& sample=map.first[size_t(ty)*map.stride+tx];
                        r=sample.r;g=sample.g;b=sample.b;
                    } else if (options.effect == SpriteEffect::Blue) {
                        const unsigned light = (unsigned(r)*77+unsigned(g)*151+unsigned(b)*28+128)/256;
                        r=uint8_t(light*3/4);g=uint8_t(std::min(255u,light*9/8));b=uint8_t(std::min(255u,light*265/100));
                    } else if (options.effect == SpriteEffect::Cloak && rw && rh) {
                        const int left=cx*2+(flip?-pose.left-pose.width:pose.left), top=cy*2+pose.top;
                        const int px=flip?pose.width-1-(dx-left):dx-left;
                        const auto& diffuse=pose.first[size_t(dy-top)*pose.stride+px];
                        const unsigned luminance=77*diffuse.r+151*diffuse.g+28*diffuse.b;
                        if (luminance*8 < options.cloak_threshold*65280) {
                            const int shift=(luminance+4096)/8192;
                            const int sx=std::min(rw-1,dx-rx0+shift);
                            const auto& color=refract_background[size_t(dy-ry0)*rw+sx];
                            r=color[0];g=color[1];b=color[2];
                        }
                    }
                    const int x = dx >> 1, y = dy >> 1;
                    const size_t i = size_t(y)*pitch + x;
                    auto& q = acquire(i, wpe + size_t(indexed[i])*4);
                    auto& dst = q[((dy & 1) << 1) | (dx & 1)];
                    if (options.effect == SpriteEffect::Additive) {
                        dst={uint8_t(std::min(255u,unsigned(dst[0])+(unsigned(r)*a+127)/255)),
                             uint8_t(std::min(255u,unsigned(dst[1])+(unsigned(g)*a+127)/255)),
                             uint8_t(std::min(255u,unsigned(dst[2])+(unsigned(b)*a+127)/255)),255};
                    } else if (a == 255) dst = {r,g,b,255};
                    else {
                        const unsigned inv = 255 - a;
                        dst = {uint8_t((unsigned(r)*a + dst[0]*inv + 127)/255),
                               uint8_t((unsigned(g)*a + dst[1]*inv + 127)/255),
                               uint8_t((unsigned(b)*a + dst[2]*inv + 127)/255),255};
                    }
                    x0 = std::min(x0,x); x1 = std::max(x1,x);
                    y0 = std::min(y0,y); y1 = std::max(y1,y);
                }, material_lighting);
        } catch (const std::bad_alloc&) {
            // Retain earlier HD terrain and units. Only this pose falls back;
            // its partial writes must not hide the caller's indexed redraw.
            block_growth_failed=true;
            retire_pose(pose,cx,cy,flip,tint,material_lighting);
            return false;
        }
        // Classic background-reading effects still consume their original
        // indexed input, including the art underneath them. Only covered
        // effect pixels retire detail; untouched neighbors retain native RGB.
        for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
            const size_t i = size_t(y)*pitch+x;
            if (auto* q = covered(i)) {
                unsigned rgb[3] = {};
                for (const auto& c : *q) for (int k=0;k<3;++k) rgb[k] += c[k];
                indexed[i] = palette.index((rgb[0]+2)/4,(rgb[1]+2)/4,(rgb[2]+2)/4);
            }
        }
        return true;
    }
    void present(uint8_t* out, size_t stride, const uint8_t* classic, size_t classic_stride,
                 int w, int h, int density = 2) const {
        // Resolve each output pixel once. At display-sized zoom-out, average
        // the final four truecolor samples rather than quantizing through WPE.
        // Native UI / retired coverage still comes from the classic canvas.
        const bool detail = !scene && active() && w == width && h == height;
        if(!detail && density==1 && stride==size_t(w)*4 && classic_stride==stride) {
            std::memcpy(out,classic,stride*size_t(h));
            return;
        }
        for (int y=0; y<h; ++y) {
            const uint8_t* src = classic + size_t(y)*classic_stride;
            uint8_t* row = out + size_t(y)*density*stride;
            if(!detail || y>=draw_height) {
                if(density==1) std::memcpy(row,src,size_t(w)*4);
                else {
                    for(int x=0;x<w;++x) {
                        std::memcpy(row+size_t(x)*8,src+size_t(x)*4,4);
                        std::memcpy(row+size_t(x)*8+4,src+size_t(x)*4,4);
                    }
                    std::memcpy(row+stride,row,size_t(w)*8);
                }
                continue;
            }
            for(int x=0;x<w;) {
                const size_t offset=size_t(y)*pitch+x;
                const unsigned first=unsigned(offset&31);
                const int count=std::min(w-x,int(32-first));
                const uint32_t slot=slots[offset>>5];
                const Block* block=slot?&blocks[slot-1]:nullptr;
                const uint32_t bits=block?block->live>>first:0;
                for(int j=0;j<count;++j) {
                    const size_t pixel=size_t(x+j);
                    if(bits&(uint32_t(1)<<j)) {
                        const auto& q=block->quads[first+j];
                        if(density==2) {
                            std::memcpy(row+pixel*8,q.data(),8);
                            std::memcpy(row+stride+pixel*8,q.data()+2,8);
                        } else {
                            const uint32_t averaged=box_rgba4(reinterpret_cast<const uint8_t*>(q.data()));
                            std::memcpy(row+pixel*4,&averaged,4);
                        }
                    } else if(density==2) {
                        std::memcpy(row+pixel*8,src+pixel*4,4);
                        std::memcpy(row+pixel*8+4,src+pixel*4,4);
                        std::memcpy(row+stride+pixel*8,row+pixel*8,8);
                    } else std::memcpy(row+pixel*4,src+pixel*4,4);
                }
                x+=count;
            }
        }
    }

};

// Borrowed only during one ordered world rendering call. Scratch GRP draws
// are guarded by their destination address. Always restore on error or return.
inline thread_local DetailPlane* observing = nullptr;
struct ObserveFrame {
    DetailPlane* previous;
    explicit ObserveFrame(DetailPlane* plane) : previous(observing) { observing = plane; }
    ~ObserveFrame() { observing = previous; }
};

}}}
#endif
