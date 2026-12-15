// Compare actual GLES pixels as two installed art generations alternate with Classic.
#define main previous_graphics_switch_main
#include "native_graphics_switch140.cpp"
#undef main
#include "async_fixture159.h"

static std::vector<uint8_t> scene_pixels(const fs::path& path, bool enabled) {
    set_graphics_memory_profile133(enabled ? hd::EXPANDED133 : hd::CLASSIC133);
    if (!enabled) {
        trim_graphics_memory133();
        stardroid::gpu::trim_hd_resources();
    }
    need(set_hd2_sprites(path.string(), enabled) > 0, "Switch lost the installed art");
    auto pack = std::atomic_load(&hd::active_pack);
    need(bool(pack) == enabled, "Wrong active generation");
    uint8_t palette[1024]{};
    palette[4] = 43;
    std::vector<uint8_t> indexed(64 * 64, 1);
    hd::DetailPlane plane;
    hd::SceneScope scope(&stardroid::gpu::scene());
    need(plane.begin(enabled, indexed.data(), 64, 64, 64, 64, palette), "Could not start scene");
    if (pack) {
        auto sprite = pack->get(0, 0, false);
        const uint8_t tint[] = {255, 255, 255};
        need(sprite && stardroid::gpu::scene().draw(sprite->poses[0], 20, 20, false, tint, false, {}, nullptr),
             "Generation did not draw");
    }
    plane.finish_gpu();
    need(stardroid::gpu::valid() && glIsTexture(stardroid::gpu::world_texture()), "Missing active world target");
    GLint before = 0, after = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &before);
    auto pixels = gpu132_read_texture(stardroid::gpu::world_texture(), stardroid::gpu::world_width(),
                                      stardroid::gpu::world_height());
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &after);
    need(before == after && glGetError() == GL_NO_ERROR, "Readback changed renderer bindings");
    plane.release();
    return pixels;
}

int main(int argc, char** argv) {
    try {
        need(argc == 3, "Usage: test classic-data-directory empty-work-directory");
        const fs::path root = argv[2], base = root / "base", skin = root / "carbot";
        async_fixture159::generation(base, 0xf800, false, false);
        async_fixture159::generation(skin, 0x001f, false, false);
        {
        Gpu132Egl egl;
        const auto classic = scene_pixels(base, false);
        stardroid::gpu::release();
        const auto normal = scene_pixels(base, true);
        stardroid::gpu::release();
        const auto carbot = scene_pixels(skin, true);
        need(classic != normal && classic != carbot && normal != carbot, "Fixture modes indistinguishable");
        for (int cycle = 0; cycle < 3; ++cycle) {
            need(scene_pixels(base, true) == normal, "Skin pixels leaked into HD");
            need(scene_pixels(base, false) == classic, "HD pixels leaked into Classic");
            need(scene_pixels(skin, true) == carbot, "Classic state leaked into skin");
        }
        stardroid::gpu::release();
        }
        std::cout << "PASS 12 real GLES captures across three distinct art modes\n";
        std::string directory = base.string();
        char map[] = "app/src/main/assets/native/weave.scx";
        char* stockArgs[] = {argv[0], argv[1], directory.data(), map};
        return previous_graphics_switch_main(4, stockArgs);
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
    return 0;
}
