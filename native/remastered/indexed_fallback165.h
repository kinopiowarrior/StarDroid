#ifndef STARDROID_INDEXED_FALLBACK165_H
#define STARDROID_INDEXED_FALLBACK165_H
#include "fog_grid165.h"
#include <array>
#include <vector>
#include <new>

namespace stardroid { namespace remastered { namespace live {
// Preserve the exact original indexed underlay without rebuilding it below
// fully opaque GPU terrain. A destination read/write resolves its whole cell
// once; later writes cannot be overwritten by a deferred terrain/fog replay.
class IndexedFallback165 {
public:
    using Raster = void(*)(void*,size_t,uint8_t*,size_t,int,int,int,int,int,int);
    struct Statistics { uint64_t deferred_tiles=0,resolved_tiles=0,fog_pixels=0; };
private:
    struct Cell { size_t tile=0; bool terrain=false,fog=false; };
    std::vector<Cell> cells;
    std::vector<uint8_t> fog_levels;
    std::array<uint8_t,8192> dark{};
    FogGrid165 fog;
    uint8_t* indexed=nullptr;
    size_t pitch=0;
    int width=0,height=0,origin_x=0,origin_y=0,columns=0,rows=0;
    void* context=nullptr;
    Raster raster=nullptr;
    Statistics counts;

    void resolve_cell(int x,int y) {
        auto& cell=cells[size_t(y)*columns+x];
        if(!cell.terrain&&!cell.fog)return;
        const bool terrain=cell.terrain, shade=cell.fog;
        // Clear before the callback, including when a callback observes writes.
        cell.terrain=cell.fog=false;
        const int sx=origin_x+x*32,sy=origin_y+y*32;
        const int left=std::max(0,sx),top=std::max(0,sy);
        const int right=std::min(width,sx+32),bottom=std::min(height,sy+32);
        if(terrain){raster(context,cell.tile,indexed,pitch,sx,sy,left,top,right,bottom);++counts.resolved_tiles;}
        if(shade)for(int py=top;py<bottom;++py)for(int px=left;px<right;++px) {
            const unsigned light=fog.light_at(px,py);
            if(light<31)indexed[size_t(py)*pitch+px]=dark[light*256+indexed[size_t(py)*pitch+px]];
            ++counts.fog_pixels;
        }
    }
public:
    void reset() noexcept {
        indexed=nullptr;context=nullptr;raster=nullptr;columns=rows=0;fog={};counts={};
        cells.clear();fog_levels.clear();
    }
    void release() noexcept { reset();std::vector<Cell>().swap(cells);std::vector<uint8_t>().swap(fog_levels); }
    bool configure(uint8_t* data,size_t stride,int w,int h,int camera_x,int camera_y,void* ctx,Raster callback) {
        reset();
        if(!data||!callback||w<=0||h<=0||stride<size_t(w)||int64_t(w)*h>(4u<<20))return false;
        const int ox=-(camera_x-FogGrid165::floor32(camera_x)*32);
        const int oy=-(camera_y-FogGrid165::floor32(camera_y)*32);
        const int cols=(w-ox+31)/32,rs=(h-oy+31)/32;
        try {cells.assign(size_t(cols)*rs,{});}catch(const std::bad_alloc&){return false;}
        indexed=data;pitch=stride;width=w;height=h;origin_x=ox;origin_y=oy;columns=cols;rows=rs;context=ctx;raster=callback;
        return true;
    }
    bool active() const {return indexed!=nullptr;}
    // Full visible cells only. Register immediately after the matching atomic
    // opaque GPU draw; registration cannot allocate or fail after preflight.
    bool can_defer(int x,int y) const {
        return indexed&&x>=0&&y>=0&&x<=width-32&&y<=height-32
            &&(x-origin_x)%32==0&&(y-origin_y)%32==0;
    }
    void defer(size_t tile,int x,int y) {
        auto& cell=cells[size_t((y-origin_y)/32)*columns+(x-origin_x)/32];
        cell.tile=tile;cell.terrain=true;++counts.deferred_tiles;
    }
    // Allocate/copy before asking the GPU to consume fog. An unsupported path
    // leaves the original CPU loop available with no deferred fog activated.
    bool prepare_fog(const FogGrid165& grid) {
        if(!indexed||!grid.valid())return false;
        try {fog_levels.assign(grid.levels,grid.levels+size_t(grid.width)*grid.height);}
        catch(const std::bad_alloc&){return false;}
        std::copy_n(grid.dark,dark.size(),dark.begin());fog=grid;fog.levels=fog_levels.data();fog.dark=dark.data();
        return true;
    }
    void activate_fog() {for(auto& cell:cells)cell.fog=true;}
    void resolve(int left,int top,int right,int bottom) {
        if(!indexed)return;
        left=std::max(0,left);top=std::max(0,top);right=std::min(width,right);bottom=std::min(height,bottom);
        if(left>=right||top>=bottom)return;
        const int x0=(left-origin_x)/32,y0=(top-origin_y)/32;
        const int x1=(right-1-origin_x)/32,y1=(bottom-1-origin_y)/32;
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)resolve_cell(x,y);
    }
    void resolve_span(size_t offset,size_t count) {
        if(!indexed||!count)return;
        while(count) {
            const size_t y=offset/pitch,x=offset%pitch,n=std::min(count,pitch-x);
            if(y>=size_t(height))return;
            if(x<size_t(width))resolve(int(x),int(y),int(std::min(size_t(width),x+n)),int(y)+1);
            count-=n;offset+=n;
        }
    }
    Statistics statistics() const {return counts;}
    size_t memory_bytes() const {return cells.capacity()*sizeof(Cell)+fog_levels.capacity();}
};
}}}
#endif
