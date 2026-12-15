// Drive the actual native game and caller-owned Classic iscript. Rendering
// fixes must preserve each Dragoon/Fenix death frame and its original lifetime.
#include "runtime.cpp"
#include <array>
#include <iostream>
#include <vector>

using namespace bwgame;

static unsigned checks197 = 0;
static void need197(bool value, const char* message) {
    ++checks197;
    if (!value) throw std::runtime_error(message);
}

struct Death197 {
    int type, heading;
    xy position;
    std::vector<int> body, offset, remains;
};

int main(int argc, char** argv) { try {
    need197(argc == 5, "Usage: death197 STARDAT BROODAT PATCH MAP");
    for (int i = 0; i < 3; ++i) open_archive(i, argv[i + 1]);
    open_archive(3, argv[4]);
    openbw_init(640, 480, 1, 0);
    g_ui->competitive = false;
    g_ui->fog_player = -1;
    std::vector<Death197> deaths;
    std::vector<unit_t*> units;
    for (const auto type : {UnitTypes::Protoss_Dragoon, UnitTypes::Hero_Fenix_Dragoon}) {
        for (int facing = 0; facing < 32; ++facing) {
            const int slot = int(units.size());
            const xy position(640 + (slot % 8) * 128, 640 + (slot / 8) * 128);
            auto* unit = g_ui->create_completed_unit(g_ui->get_unit_type(type), position, 0);
            need197(unit && unit->sprite, "Cannot spawn death scenario unit");
            g_ui->set_unit_heading(unit, g_ui->direction_from_index(facing * 8));
            need197(unit->sprite->main_image->image_type->id == ImageTypes::IMAGEID_Dragoon,
                    "Unexpected Dragoon or Fenix image identity");
            deaths.push_back({int(type), facing * 8, unit->position, {}, {}, {}});
            units.push_back(unit);
        }
    }
    for (auto* unit : units) g_ui->kill_unit(unit);
    // Death image 122 is non-directional after the death script resets the
    // offset, although flag_has_directional_frames remains set on the image.
    constexpr std::array<int, 16> expected = {
        408, 409, 409, 410, 410, 411, 411, 412,
        412, 413, 413, 414, 414, 414, -1, -1
    };
    for (size_t tick = 0; tick < expected.size(); ++tick) {
        native_step();
        for (auto& death : deaths) {
            int body = -1, offset = -1, remains = -1;
            for (const auto& line : g_ui->st.sprites_on_tile_line) for (auto* sprite : ptr(line)) {
                if (sprite->position != death.position) continue;
                for (const auto* image : ptr(sprite->images)) {
                    const unsigned id = unsigned(image->image_type->id);
                    if (id == 122) {
                        need197(body == -1, "Duplicate death body at scenario position");
                        body = int(image->frame_index);
                        offset = int(image->frame_index_offset);
                        const auto& classic = image->grp->frame_at105(image->frame_index);
                        need197(classic.size.x > 0 && classic.size.y > 0,
                                "Classic death geometry is empty");
                        need197(image->iscript_state.animation == 1, "Death animation changed");
                    } else if (id == 124) remains = int(image->frame_index);
                }
            }
            death.body.push_back(body);
            death.offset.push_back(offset);
            death.remains.push_back(remains);
            need197(body == expected[tick], "Dragoon death frame or timing changed");
            need197(offset == (body < 0 ? -1 : 0), "Death did not reset directional offset");
            need197(tick < 13 ? remains == -1 : remains >= 0,
                    "Dragoon remnants appeared at the wrong time");
        }
    }
    std::cout << "RESULT {\"passed\":true,\"checks\":" << checks197
              << ",\"variants\":64,\"unitTypes\":[66,80],\"facingsPerType\":32"
                 ",\"bodyImage\":122,\"remnantsImage\":124,\"visibleSimulationFrames\":14"
                 ",\"bodyFrames\":[408,409,409,410,410,411,411,412,412,413,413,414,414,414]"
                 ",\"deathOffsetAlwaysZero\":true,\"classicFramesNonempty\":true"
                 ",\"remnantsStartFrame\":13,\"fullNativeEngine\":true}\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << "FAIL " << error.what() << '\n';
    return 1;
} }
