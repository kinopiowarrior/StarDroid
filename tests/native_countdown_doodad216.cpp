// The user's original campaign archive supplies the map and art. Nothing is bundled here.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include "../native/runtime.cpp"
#include <filesystem>
#include <fstream>
#include <iostream>

namespace gpu = stardroid::gpu;
namespace hd = stardroid::remastered::live;
using namespace bwgame;
using Pixels = std::vector<uint8_t>;
static constexpr int width = 640, height = 480, player = 1;
static constexpr uint8_t mask = 1 << player;

static void require(bool condition, const std::string& reason) {
    if (!condition) throw std::runtime_error(reason);
}

static Pixels capture(bool use_gpu) {
    g_ui->screen_pos = {512, 2272};
    if (use_gpu) {
        g_ui->external_minimap = true;
        g_ui->hd2_output_requested = true;
        g_ui->hd2_visible_height = height;
        hd::SceneScope scope(&gpu::scene());
        auto count = gpu::statistics().classic_draws;
        openbw_render(0);
        gpu::scene().flush();
        require(gpu::valid() && gpu::statistics().classic_draws > count, "Classic GPU did not draw");
        return gpu132_read_texture(gpu::world_texture(), width, height);
    }
    Pixels data(size_t(width) * height * 4);
    render_world_pixels(data.data(), width * 4, width, height, 0);
    return data;
}

static void write_capture(const Pixels& data, const std::string& name) {
    if (const char* directory = std::getenv("STARDROID_COUNTDOWN_CAPTURE")) {
        std::ofstream out(std::filesystem::path(directory) / (name + ".rgba"), std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()), data.size());
        require(bool(out), "Failed to write requested capture");
    }
}

static std::vector<uint16_t> sight() {
    std::vector<uint16_t> result;
    for (const auto& t : g_ui->st.tiles) result.push_back(uint16_t(t.visible) << 8 | t.explored);
    return result;
}

static bool check_view(const char* state, bool gpu_renderer) {
    const size_t pitch = g_ui->game_st.map_tile_width;
    auto& tiles = g_ui->st.tiles;
    const auto before = sight();
    const std::string label = std::string(state) + (gpu_renderer ? "-gpu" : "-cpu");
    const Pixels actual = capture(gpu_renderer);
    require(sight() == before, "Drawing changed the simulation visibility masks");
    write_capture(actual, label);

    // Independent oracle: all cells in the ring surrounding this 4×3 doodad
    // are in sight, except any cells hidden within its own footprint. For this
    // reference frame only, remove that interior hole and retain all map-edge
    // fog, camera, animation and palette settings. The result must match on
    // the ground just outside the doodad, where no extra sprite can be revealed.
    int hidden_cells = 0;
    for (int y = 76; y <= 80; ++y) {
        for (int x = 21; x <= 26; ++x) {
            auto& tile = tiles.at(size_t(y) * pitch + x);
            if (x == 21 || x == 26 || y == 76 || y == 80) {
                require(!(tile.visible & mask), "Screenshot doodad no longer surrounded by sight");
            } else if (tile.visible & mask) {
                ++hidden_cells;
                tile.visible &= ~mask;
                tile.explored &= ~mask;
            }
        }
    }
    require(hidden_cells > 0, "Screenshot has no hidden cells inside the doodad");
    const Pixels reference = capture(gpu_renderer);
    write_capture(reference, label + "-expected");
    for (size_t i = 0; i < tiles.size(); ++i) {
        tiles[i].visible = uint8_t(before[i] >> 8);
        tiles[i].explored = uint8_t(before[i]);
    }
    const auto differs = [&] (int x, int y) {
        const size_t index = size_t(y * width + x) * 4;
        return std::memcmp(actual.data() + index, reference.data() + index, 3) != 0;
    };
    int outside = 0;
    for (int y = 160; y < 320; ++y) for (int x = 160; x < 352; ++x) {
        if (x < 192 || x >= 320 || y < 192 || y >= 288) outside += differs(x,y);
    }
    std::cout << label << ": " << outside << " mismatched neighboring ground pixels, " << hidden_cells << " hidden blocker cells\n";
    return outside == 0;
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: test <core MPQ directory> <original BroodWar.mpq>");
        const std::filesystem::path core = argv[1];
        Gpu132Egl context;
        open_archive(0, (core / "StarDat.mpq").string());
        open_archive(1, (core / "BrooDat.mpq").string());
        open_archive(2, (core / "patch_rt.mpq").string());
        open_archive(3, argv[2]);
        openbw_init_campaign(width, height, 308);
        for (int i = 0; i < 32; ++i) native_step();
        require(g_ui->fog_player == player && g_ui->game_st.map_tile_width == 192,
                "Incorrect mission or viewer");
        bool passed = check_view("base", false);
        passed &= check_view("base", true);
        unit_t* zeratul = nullptr;
        for (auto* unit : ptr(g_ui->st.player_units[player])) {
            if (unit->unit_type->id == UnitTypes::Hero_Zeratul) zeratul = unit;
        }
        require(zeratul, "Zeratul missing");
        g_ui->move_unit(zeratul, {878,2598});
        for (int i = 0; i < 24; ++i) native_step();
        g_ui->refresh_unit_vision(zeratul);
        passed &= check_view("zeratul", false);
        passed &= check_view("zeratul", true);
        close_game();
        gpu::release();
        require(passed, "A shaded rectangle remains around the Countdown doodad");
        std::cout << "PASS Countdown camera positions on Classic CPU and " << context.renderer() << "\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
