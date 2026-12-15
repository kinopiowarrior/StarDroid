#ifndef STARDROID_STAR_OCCLUSION162_H
#define STARDROID_STAR_OCCLUSION162_H

#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <vector>

namespace stardroid { namespace remastered { namespace live {

// Current-frame, conservative proof that every visible sample of a star lies
// beneath fully opaque base terrain. A partial/unknown tile never hides a star.
// Coordinates match the HD2 star plane (two samples per logical pixel), even
// when the experimental renderer chooses a lower output sample density.
class StarOcclusion162 {
    int width_=0,height_=0,camera_x_=0,camera_y_=0,first_x_=0,first_y_=0,columns_=0,rows_=0;
    std::vector<uint8_t> opaque_;
    static int floor_div(int64_t value,int divisor) {
        return int(value>=0 ? value/divisor : -((-value+divisor-1)/divisor));
    }
public:
    void clear() noexcept { width_=height_=columns_=rows_=0; }
    bool active() const { return width_>0 && height_>0; }
    size_t bytes() const { return opaque_.capacity(); }
    void begin(int camera_x,int camera_y,int width,int height) {
        clear();
        if(width<=0||height<=0||width>16384||height>16384)return;
        const int first_x=floor_div(camera_x,32),first_y=floor_div(camera_y,32);
        const int columns=floor_div(int64_t(camera_x)+width-1,32)-first_x+1;
        const int rows=floor_div(int64_t(camera_y)+height-1,32)-first_y+1;
        if(columns<=0||rows<=0||size_t(columns)*rows>(1u<<20))return;
        opaque_.assign(size_t(columns)*rows,0);
        width_=width;height_=height;camera_x_=camera_x;camera_y_=camera_y;
        first_x_=first_x;first_y_=first_y;columns_=columns;rows_=rows;
    }
    void mark_opaque_tile(int tile_x,int tile_y) {
        const int x=tile_x-first_x_,y=tile_y-first_y_;
        if(active()&&x>=0&&y>=0&&x<columns_&&y<rows_)opaque_[size_t(y)*columns_+x]=1;
    }
    bool covered(int left,int top,int width,int height) const {
        if(!active()||width<=0||height<=0)return false;
        const int64_t x0=std::max<int64_t>(0,left),y0=std::max<int64_t>(0,top);
        const int64_t x1=std::min<int64_t>(int64_t(width_)*2,int64_t(left)+width);
        const int64_t y1=std::min<int64_t>(int64_t(height_)*2,int64_t(top)+height);
        if(x0>=x1||y0>=y1)return true;
        const int from_x=floor_div(int64_t(camera_x_)*2+x0,64)-first_x_;
        const int from_y=floor_div(int64_t(camera_y_)*2+y0,64)-first_y_;
        const int to_x=floor_div(int64_t(camera_x_)*2+x1-1,64)-first_x_;
        const int to_y=floor_div(int64_t(camera_y_)*2+y1-1,64)-first_y_;
        if(from_x<0||from_y<0||to_x>=columns_||to_y>=rows_)return false;
        for(int y=from_y;y<=to_y;++y)for(int x=from_x;x<=to_x;++x)
            if(!opaque_[size_t(y)*columns_+x])return false;
        return true;
    }
};

}}}
#endif
