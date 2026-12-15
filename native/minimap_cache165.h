#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

// Presentation-only. Reuse the 128px minimap between simulation ticks, but
// retain live camera, palette, fog/viewer and command changes while paused.
// Authored EUD edits and animated alerts deliberately use the original path.
namespace native_minimap165 {
struct Key {
    uint64_t generation = 0;
    std::array<int, 21> state{};
    std::array<uint8_t, 1024> palette{};
    std::array<uint8_t, 12> colors{};
    bool operator==(const Key& other) const {
        return generation == other.generation && state == other.state &&
               palette == other.palette && colors == other.colors;
    }
};

template<class UI> Key key(UI& ui, uint64_t generation) {
    Key out; out.generation = generation;
    const auto area = ui.get_minimap_bitmap_area();
    const auto view = ui.minimap_viewport(area);
    out.state = {{int(ui.st.current_frame), ui.fog_player, ui.fog_level,
        int(ui.minimap_terrain), int(ui.game_st.map_tile_width), int(ui.game_st.map_tile_height),
        area.from.x, area.from.y, area.to.x, area.to.y,
        view.from.x, view.from.y, view.to.x, view.to.y,
        ui.tileset_img.minimap_flat_color, ui.tileset_img.own_minimap_color,
        ui.tileset_img.resource_minimap_color, int(ui.my_player),
        int(ui.game_st.tileset_index), int(ui.terrain_images_dirty97),
        ui.fog_player >= 0 ? int(ui.st.shared_vision[ui.fog_player]) : 0}};
    std::copy_n(ui.tileset_img.wpe.begin(), out.palette.size(), out.palette.begin());
    for (unsigned owner = 0; owner < out.colors.size(); ++owner)
        out.colors[owner] = ui.minimap_player_color101(owner);
    return out;
}

class Cache {
    Key previous_{};
    bool valid_ = false;
    std::array<uint8_t, 128 * 128 * 4> pixels_{};
    uint64_t version_ = 0;
public:
    void invalidate() { valid_ = false; }
    uint64_t version() const { return version_; }
    const uint8_t* pixels() const { return pixels_.data(); }
    template<class UI> bool refresh(UI& ui, uint64_t generation, bool alertsActive) {
        const bool reusable = !ui.game_st.eud_enabled95 && !alertsActive &&
            !ui.terrain_images_dirty97 && ui.tileset_img.wpe.size() == 1024;
        Key now{};
        if (reusable) {
            now = key(ui, generation);
            if (valid_ && now == previous_) return false;
        }
        // Commit only after a successful draw. A failed draw or import must
        // never validate partial pixels for a subsequent Android frame.
        valid_ = false;
        const auto* source = ui.minimap_rgba();
        std::copy_n(source, pixels_.size(), pixels_.begin());
        previous_ = now; valid_ = reusable; ++version_;
        return true;
    }
};
}
