#pragma once

#include "game_types.h"

namespace bwgame {

// Sight can leave a few cells behind an impassable part of a doodad dark even
// when its whole outline is in view. Feeding those samples into the fog blur
// casts a halo onto the surrounding ground. This tests the static artwork only.
inline bool enclosed_doodad_fog216(const a_vector<uint8_t>& cv5, const a_vector<tile_id>& art,
        const a_vector<tile_t>& tiles, int width, int height, int x, int y, uint8_t mask) {
    if (x < 0 || y < 0 || x >= width || y >= height || art.size() != tiles.size() ||
            tiles.size() != size_t(width) * height) return false;
    const size_t pos = size_t(y) * width + x;
    const auto source = art[pos];
    size_t group = source.group_index();
    if (!(tiles[pos].visible & mask) || !(tiles[pos].flags & tile_t::flag_unwalkable) ||
            group < 1024 || group >= cv5.size() / 52) return false;

    // In CV5 each row of a doodad has one group; the low four MTXM bits
    // select the column. Dimensions and ID repeat in each 52-byte row.
    auto field = [&](size_t g, size_t offset) {
        const auto* p = cv5.data() + g * 52 + offset;
        return int(p[0]) | (int(p[1]) << 8);
    };
    const int id = field(group,12), w = field(group,14), h = field(group,16);
    if (w < 1 || w > 16 || h < 1 || h >= height || int(source.subtile_index()) >= w) return false;
    size_t first = group;
    while (first > 1024 && group - first + 1 < size_t(h) && field(first-1,12) == id) --first;
    const int left = x - int(source.subtile_index()), top = y - int(group-first);
    if (left <= 0 || top <= 0 || left+w >= width || top+h >= height || first+h > cv5.size()/52) return false;

    bool partly_visible = false, hidden_blocker = false;
    for (int row = -1; row <= h; ++row) {
        for (int column = -1; column <= w; ++column) {
            const size_t at = size_t(top+row) * width + left+column;
            const auto& tile = tiles[at];
            const bool visible = !(tile.visible & mask);
            if (row < 0 || row == h || column < 0 || column == w) {
                if (!visible) return false;
                continue;
            }
            if (art[at].raw_value != tile_id(first+row, size_t(column)).raw_value) return false;
            if (visible) partly_visible = true;
            else {
                if (!(tile.flags & tile_t::flag_unwalkable)) return false;
                hidden_blocker |= bool(tile.flags & tile_t::flag_very_high);
            }
        }
    }
    return partly_visible && hidden_blocker;
}

}
