#ifndef STARDROID_CLASSIC_STARS157_H
#define STARDROID_CLASSIC_STARS157_H
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace stardroid {
// Original indexed parallax/star.spk. Keep the authored positions, images and
// five depth rates; this is not a procedural replacement for missing artwork.
class ClassicStars157 {
    struct Star { int x,y,w,h; size_t pixels; };
    std::vector<uint8_t> bytes_;
    std::vector<std::vector<Star>> layers_;
    static uint16_t u16(const uint8_t* p) { return uint16_t(p[0]) | uint16_t(p[1])<<8; }
    static uint32_t u32(const uint8_t* p) { return uint32_t(u16(p)) | uint32_t(u16(p+2))<<16; }
    static int wrap(int64_t value,int period) { int v=int(value%period);return v<0?v+period:v; }
    static int64_t scroll(int camera,int rate) {
        const int64_t value=-int64_t(camera)*rate;
        return value>=0?value/256:-((-value+255)/256);
    }
public:
    // Reverse the original front-to-back zero-key pass, so GPU stars can be
    // drawn as an opaque indexed background before zero-key space terrain.
    // Geometry/scrolling remain identical; callback receives borrowed pixels.
    template<class Draw>
    void draw_quads169(int camera_x,int camera_y,int map_width,int map_height,
                       int width,int height,Draw&& draw)const {
        const int left=int(std::min<int64_t>(width,std::max<int64_t>(0,-int64_t(camera_x))));
        const int top=int(std::min<int64_t>(height,std::max<int64_t>(0,-int64_t(camera_y))));
        const int right=int(std::min<int64_t>(width,int64_t(map_width)-camera_x));
        const int bottom=int(std::min<int64_t>(height,int64_t(map_height)-camera_y));
        if(left>=right||top>=bottom)return;
        for(size_t layer=0;layer<layers_.size();++layer){
            const int rate=36-int(layer)*5;
            const int64_t shift_x=scroll(camera_x,rate),shift_y=scroll(camera_y,rate);
            const auto& stars=layers_[layer];
            for(size_t i=stars.size();i-->0;){const auto& star=stars[i];
                const int base_x=wrap(int64_t(star.x)+shift_x,648)-8;
                const int base_y=wrap(int64_t(star.y)+shift_y,488)-8;
                for(int y=base_y-488;y<bottom;y+=488)for(int x=base_x-648;x<right;x+=648){
                    const int l=std::max(left,x),r=std::min(right,x+star.w),t=std::max(top,y),b=std::min(bottom,y+star.h);
                    if(l<r&&t<b)draw(bytes_.data()+star.pixels,star.w,star.h,x,y,l,t,r,b);
                }
            }
        }
    }
    void clear() { bytes_.clear();layers_.clear(); }
    bool ready() const { return !layers_.empty(); }
    size_t star_count() const { size_t n=0;for(const auto& layer:layers_)n+=layer.size();return n; }
    bool load(const uint8_t* data,size_t size) {
        clear();
        if(!data||size<4||size>(4u<<20))return false;
        const size_t count=u16(data);
        if(!count||count>5||size<2+count*2)return false;
        size_t total=0;
        for(size_t layer=0;layer<count;++layer)total+=u16(data+2+layer*2);
        if(!total||total>32768||total>(size-2-count*2)/8)return false;
        const size_t table_end=2+count*2+total*8;
        std::vector<std::vector<Star>> parsed(count);
        size_t at=2+count*2,pixel_work=0;
        for(size_t layer=0;layer<count;++layer) {
            const size_t stars=u16(data+2+layer*2);parsed[layer].reserve(stars);
            for(size_t i=0;i<stars;++i,at+=8) {
                const size_t image=u32(data+at+4);
                if(image<table_end||image>size-4)return false;
                Star star{int(u16(data+at)),int(u16(data+at+2)),int(u16(data+image)),int(u16(data+image+2)),image+4};
                if(star.x>=648||star.y>=488||!star.w||!star.h||star.w>648||star.h>488||
                    size_t(star.w)*star.h>size-star.pixels)return false;
                pixel_work+=size_t(star.w)*star.h;
                if(pixel_work>(4u<<20))return false;
                parsed[layer].push_back(star);
            }
        }
        bytes_.assign(data,data+size);layers_.swap(parsed);return true;
    }
    // Terrain is already drawn. Palette zero is the space transparency key;
    // every nonzero terrain/creep pixel remains untouched. Draw front to back
    // so overlapping stars can use the same zero-key test without a frame mask.
    // This runs before sprites and the normal fog pass, never after fog.
    template<class Write>
    void draw(int camera_x,int camera_y,int map_width,int map_height,uint8_t* indexed,
              size_t pitch,int width,int height,Write&& write) const {
        if(!indexed||width<=0||height<=0||pitch<size_t(width))return;
        const int left=int(std::min<int64_t>(width,std::max<int64_t>(0,-int64_t(camera_x))));
        const int top=int(std::min<int64_t>(height,std::max<int64_t>(0,-int64_t(camera_y))));
        const int right=int(std::min<int64_t>(width,int64_t(map_width)-camera_x));
        const int bottom=int(std::min<int64_t>(height,int64_t(map_height)-camera_y));
        if(left>=right||top>=bottom)return;
        for(size_t layer=layers_.size();layer-->0;) {
            // SPK stores highest depth first: 36,31,26,21,16 / 256.
            const int rate=36-int(layer)*5;
            const int64_t shift_x=scroll(camera_x,rate),shift_y=scroll(camera_y,rate);
            const auto& stars=layers_[layer];
            for(const auto& star:stars) {
                const int base_x=wrap(int64_t(star.x)+shift_x,648)-8;
                const int base_y=wrap(int64_t(star.y)+shift_y,488)-8;
                for(int y=base_y-488;y<bottom;y+=488)for(int x=base_x-648;x<right;x+=648) {
                    const int x0=std::max(left,x),x1=std::min(right,x+star.w);
                    const int y0=std::max(top,y),y1=std::min(bottom,y+star.h);
                    for(int py=y0;py<y1;++py)for(int px=x0;px<x1;++px) {
                        auto* dest=indexed+size_t(py)*pitch+px;
                        const uint8_t color=bytes_[star.pixels+size_t(py-y)*star.w+px-x];
                        if(color&&!*dest)write(dest,color);
                    }
                }
            }
        }
    }
};
}
#endif
