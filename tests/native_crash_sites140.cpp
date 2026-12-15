// Exercise the attached Crash Sites map and representative rendering
// transitions. This regression does not invent a map-specific rendering fix.
#include "gpu132_egl.h"
#include "../native/runtime.cpp"
#include "../native/gpu_renderer.h"
#include <filesystem>
#include <fstream>
#include <iostream>
namespace fs = std::filesystem;
namespace hd = stardroid::remastered::live;
static unsigned checks140 = 0, frames140 = 0;
static void require140(bool v, const char* reason) {
  ++checks140;
  if (!v) throw std::runtime_error(reason);
}
struct Capture140 { int w, h; std::vector<uint8_t> pixels; };
static Capture140 frame140(bool gpu, bool remastered, int zoom) {
  const uint64_t state = net_hash();
  const int width = openbw_framebuffer_width(), height = openbw_framebuffer_height();
  Capture140 result;
  if (gpu) {
    g_ui->external_minimap = true;
    g_ui->hd2_output_requested = true;
    g_ui->hd2_visible_height = hd::hud_visible_rows(height, true);
    hd::SceneScope scope(&stardroid::gpu::scene());
    openbw_render(0);
    stardroid::gpu::scene().flush();
    require140(stardroid::gpu::valid(), "GPU frame unavailable");
    result.w = stardroid::gpu::world_width();
    result.h = stardroid::gpu::world_height();
    result.pixels = gpu132_read_texture(stardroid::gpu::world_texture(), result.w, result.h);
  } else {
    const int density = remastered && zoom == 100 ? 2 : 1;
    result.w = width * density; result.h = height * density;
    result.pixels.resize(size_t(result.w) * result.h * 4);
    render_world_pixels(result.pixels.data(), result.w * 4, result.w, result.h, 0);
    result.h = hd::hud_visible_rows(height, true) * density;
    result.pixels.resize(size_t(result.w) * result.h * 4);
  }
  require140(net_hash() == state, "Drawing changed synchronized state");
  ++frames140;
  return result;
}
static void equal140(const Capture140& a, const Capture140& b, const char* reason) {
  require140(a.w == b.w && a.h == b.h && a.pixels == b.pixels, reason);
}
static void fog140(bool hidden) {
  for (auto& tile : g_ui->st.tiles) tile.visible = tile.explored = hidden ? 255 : 0;
}
static void save140(const fs::path& path, const Capture140& capture) {
  std::ofstream out(path, std::ios::binary);
  out << "P6\n" << capture.w << ' ' << capture.h << "\n255\n";
  for (size_t i = 0; i < capture.pixels.size(); i += 4)
    out.write(reinterpret_cast<const char*>(capture.pixels.data() + i), 3);
}
int main(int argc, char** argv) { try {
  std::cout.setf(std::ios::unitbuf);
  require140(argc == 5, "Usage DATA PACK CRASH_SITES_MAP OUTPUT");
  Gpu132Egl egl;
  const fs::path data = argv[1], output = argv[4];
  open_archive(0, (data / "StarDat.mpq").string());
  open_archive(1, (data / "BrooDat.mpq").string());
  open_archive(2, (data / "patch_rt.mpq").string());
  open_archive(3, argv[3]);
  int races[8] = {2, 1, 0, 2, 1, 0, 0, 0};
  int controllers[8] = {1, 2, 2, 2, 2, 2, 0, 0};
  configured_init(1040, 480, 0, races, controllers, 2, true, false, true);
  require140(g_ui->game_st.map_tile_width == 192 && g_ui->game_st.map_tile_height == 192
             && g_ui->game_st.tileset_index == 5, "Wrong attached map");
  // All authored terrain IDs, including every possible screenshot region, must
  // resolve directly. This catches accidental invalid-ID -> black tile fallback.
  size_t checked_tiles = 0;
  for (size_t i = 0; i < g_ui->game_st.gfx_tiles.size(); ++i) {
    const auto tile = g_ui->game_st.gfx_tiles[i];
    require140(tile.group_index() < g_ui->game_st.cv5.size(), "Invalid authored terrain ID");
    require140(g_ui->resolve_terrain_tile(tile).raw_value == tile.raw_value, "Terrain ID fell back");
    const auto mega = g_ui->game_st.cv5[tile.group_index()].mega_tile_index[tile.subtile_index()];
    require140((g_ui->st.tiles_mega_tile_index[i] & 0x7fff) == mega, "Terrain geometry disagrees with map");
    std::array<uint8_t, 1024> indexed{};
    bwgame::draw_tile(g_ui->tileset_img, mega, indexed.data(), 32, 0, 0, 32, 32);
    bool nonblack = false;
    for (uint8_t index : indexed) {
      const auto* rgb = g_ui->tileset_img.wpe.data() + size_t(index) * 4;
      nonblack |= rgb[0] || rgb[1] || rgb[2];
    }
    require140(nonblack, "Authored tile renders entirely black");
    ++checked_tiles;
  }
  unsigned cases = 0;
  for (int mode = 0; mode < 4; ++mode) for (int zoom : {100, 50}) {
    const bool remastered = mode >= 2, gpu = mode % 2;
    set_hd2_sprites(remastered ? argv[2] : "", remastered);
    require140(bool(std::atomic_load(&hd::active_pack)) == remastered, "Graphics mode unavailable");
    // Java implements zoom by expanding the world framebuffer; the misleading
    // openbw_set_view_scale entry point only sets the minimap scale.
    openbw_resize(1040 * 100 / zoom, 480 * 100 / zoom);
    g_ui->hud_bottom_inset = 104 * 100 / zoom;
    g_ui->fog_player = 0;
    fog140(false);
    // Texture correlation suggests the southeast bridge as one candidate.
    // The screenshot coordinate is uncertain; test this representative region.
    g_ui->screen_pos = {3744 + (zoom == 50 ? 3 : 0), 3728 + (zoom == 50 ? 11 : 0)};
    const auto position = g_ui->screen_pos;
    const Capture140 visible = frame140(gpu, remastered, zoom);
    equal140(visible, frame140(gpu, remastered, zoom), "Identical paused render changed");
    const std::string name = "mode" + std::to_string(mode) + "-zoom" + std::to_string(zoom);
    save140(output / (name + "-visible.ppm"), visible);
    fog140(true);
    const auto hidden = frame140(gpu, remastered, zoom);
    require140(hidden.pixels != visible.pixels, "Fog transition did not hide terrain");
    fog140(false);
    // Hide a rectangular area at the candidate location. A later
    // reveal must restore every byte; no stale black tiles or cached fog remain.
    for (int y = 119; y <= 125; ++y) for (int x = 127; x <= 133; ++x) {
      auto& tile = g_ui->st.tiles[y * 192 + x]; tile.visible = tile.explored = 255;
    }
    const auto partial = frame140(gpu, remastered, zoom);
    require140(partial.pixels != visible.pixels, "Local fog test missed candidate terrain");
    save140(output / (name + "-fog.ppm"), partial);
    fog140(false);
    equal140(visible, frame140(gpu, remastered, zoom), "Reveal left black rectangles");
    g_ui->screen_pos = {512, 512}; frame140(gpu, remastered, zoom);
    g_ui->screen_pos = position;
    equal140(visible, frame140(gpu, remastered, zoom), "Pan reused wrong terrain");
    trim_graphics_memory133();
    if (gpu) stardroid::gpu::trim_hd_resources();
    equal140(visible, frame140(gpu, remastered, zoom), "Cache eviction left missing terrain");
    set_hd2_sprites(remastered ? "" : argv[2], !remastered);
    frame140(gpu, !remastered, zoom);
    set_hd2_sprites(remastered ? argv[2] : "", remastered);
    equal140(visible, frame140(gpu, remastered, zoom), "Graphics switch left missing terrain");
    std::cout << "CASE {\"mode\":" << mode << ",\"zoom\":" << zoom
              << ",\"worldWidth\":" << openbw_framebuffer_width()
              << ",\"worldHeight\":" << openbw_framebuffer_height()
              << ",\"outputWidth\":" << visible.w << ",\"outputHeight\":" << visible.h << "}\n";
    ++cases;
  }
  close_game(); stardroid::gpu::release();
  std::cout << "RESULT {\"passed\":true,\"checks\":" << checks140 << ",\"mapTiles\":"
            << checked_tiles << ",\"cases\":" << cases << ",\"frames\":" << frames140
            << ",\"missingRectanglesReproduced\":false,\"screenshotSpecificTerrainFix\":false}\n";
} catch (const std::exception& error) { std::cerr << "FAIL " << error.what() << '\n'; return 1; } }
