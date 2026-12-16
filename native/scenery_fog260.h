#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace bwgame {

// PC 1.16.1 (00487690, 00402570) tests the exploration bits over the
// original sprite canvas. The cropped frame can be just the canopy, and
// the terrain below it is already drawn before sprites. Round the extent
// separately from the origin, including C++ truncation near map edges.
// Zero margin gives the PC footprint. A drawing pass can include the
// surrounding samples used by its fog filter without changing any tile.
template<class Tiles>
inline bool scenery_explored260(const Tiles& tiles, int map_width, int map_height,
        int x, int y, int width, int height, uint8_t viewer, int margin = 0) {
    if (map_width <= 0 || map_height <= 0 || x < 0 || y < 0 ||
        x / 32 >= map_width || y / 32 >= map_height ||
        tiles.size() != size_t(map_width) * map_height) return false;
    const int left = (x - width / 2) / 32;
    const int top = (y - height / 2) / 32;
    const int end_x = std::min(map_width, left + (width + 31) / 32 + margin);
    const int end_y = std::min(map_height, top + (height + 31) / 32 + margin);
    for (int ty = std::max(0, top - margin); ty < end_y; ++ty) {
        for (int tx = std::max(0, left - margin); tx < end_x; ++tx) {
            if (!(tiles[size_t(ty) * map_width + tx].explored & viewer)) return true;
        }
    }
    return false;
}

}
