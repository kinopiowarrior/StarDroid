#ifndef STARDROID_FOG_GRID165_H
#define STARDROID_FOG_GRID165_H
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace stardroid { namespace remastered { namespace live {
// Borrowed visual levels after the engine's original visibility/blur pass.
// This contains no simulation visibility, detection or observer state.
struct FogGrid165 {
    const uint8_t* levels = nullptr;
    int width = 0, height = 0, base_tile_x = 0, base_tile_y = 0;
    int camera_x = 0, camera_y = 0;
    const uint8_t* dark = nullptr;
    bool valid() const {
        return levels && dark && width >= 2 && height >= 2 && width <= 4096 && height <= 4096
            && int64_t(width)*height <= 65536
            && camera_x >= -1048576 && camera_x <= 1048576
            && camera_y >= -1048576 && camera_y <= 1048576
            && base_tile_x >= -1048576 && base_tile_x <= 1048576
            && base_tile_y >= -1048576 && base_tile_y <= 1048576;
    }
    static int floor32(int value) { return value >= 0 ? value/32 : -int((-int64_t(value)+31)/32); }
    unsigned light_at(int x, int y) const {
        const int mx=camera_x+x-16, my=camera_y+y-16;
        const int tx=floor32(mx), ty=floor32(my), fx=mx-tx*32, fy=my-ty*32;
        const int gx=std::max(0,std::min(width-2,tx-base_tile_x));
        const int gy=std::max(0,std::min(height-2,ty-base_tile_y));
        const auto* top=levels+size_t(gy)*width+gx;
        const auto* bottom=top+width;
        const unsigned a=top[0]*(32-fx)+top[1]*fx;
        const unsigned b=bottom[0]*(32-fx)+bottom[1]*fx;
        return (a*(32-fy)+b*fy)>>10;
    }
};
}}}
#endif
