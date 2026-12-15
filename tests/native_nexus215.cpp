// Check the indexed Classic renderers against the original GRP and tileset lookups.
#include "gpu132_egl.h"
#include "../native/gpu_renderer.h"
#include "../native/runtime.cpp"
#include <filesystem>
#include <iostream>
#include <numeric>

namespace hd = stardroid::remastered::live;
namespace gpu = stardroid::gpu;
using namespace bwgame;

static void check(bool value, const char* reason) {
    if (!value) throw std::runtime_error(reason);
}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Expected directory containing the three core MPQs");
        const std::filesystem::path core = argv[1];
        Gpu132Egl egl;
        open_archive(0, (core / "StarDat.mpq").string());
        open_archive(1, (core / "BrooDat.mpq").string());
        open_archive(2, (core / "patch_rt.mpq").string());
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int races[8] = {2, 1}, controllers[8] = {1, 1};
        constexpr int width = 256, height = 256;
        configured_init(width, height, 0, races, controllers, 2, true, false, true);
        auto& ui = *g_ui;
        ui.screen_pos = {0, 0};
        ui.screen_width = width;
        ui.screen_height = height;
        sprite_t sprite{};
        sprite.position = {width / 2, height / 2};
        image_t image{};
        ui.initialize_image(&image, ui.get_image_type(ImageTypes::IMAGEID_Nexus_Overlay), &sprite, {});
        ui.set_image_modifier(&image, image.image_type->modifier);
        sprite.main_image = &image;
        check(image.remap_palette104 == 3 && image.grp->frames.size() == 5, "Unexpected Nexus artwork");

        std::array<uint8_t, 1024> palette{};
        for (int i = 0; i < 256; ++i) {
            palette[i * 4] = uint8_t(i);
            palette[i * 4 + 3] = 255;
        }
        std::vector<uint8_t> background(width * height);
        for (int i = 0; i < width * height; ++i) background[i] = uint8_t(i + i / width * 7);

        // Original 1.16.1 x86 blitter 0x40B596, using this same indexed surface and Desert bfire.pcx.
        constexpr std::array<uint32_t,5> desert_hashes = {0x316d8665,0x6018a9dd,0x316d8665,0x25e08191,0xba8aa5d2};
        for (auto& tileset : ui.all_tileset_img) {
            ui.tileset_img.light_pcx[2] = tileset.light_pcx[2];
            const auto& retail = tileset.light_pcx[2].data;
            check(retail.size() == 40 * 256, "Unexpected stock blue-fire table");
            for (size_t n = 0; n < image.grp->frames.size(); ++n) {
                image.frame_index = n;
                const auto& frame = image.grp->frames[n];
                const auto pos = ui.get_image_map_position(&image);
                const auto decoded = classic_pixels169(frame);
                auto expected = background;
                size_t neutral = 0, active = 0;
                for (int y = 0; y < int(frame.size.y); ++y) {
                    for (int x = 0; x < int(frame.size.x); ++x) {
                        const auto p = 2 * (y * int(frame.size.x) + x);
                        if (!decoded[p + 1]) continue;
                        unsigned intensity = decoded[p];
                        if (intensity == 40) ++neutral;
                        else ++active;
                        check(intensity > 0 && intensity <= 40, "Unexpected glow intensity");
                        auto& color = expected[(pos.y + y) * width + pos.x + x];
                        color = retail[(intensity - 1) * 256 + color];
                    }
                }
                check(neutral > 0 && (n == 1 ? active == 0 : active > 0), "Unexpected animation mask");
                auto cpu = background;
                ui.draw_image(&image, cpu.data(), width, 0);
                if (&tileset == &ui.all_tileset_img.at(5)) {
                    uint32_t hash=2166136261u;
                    for (auto color : cpu) hash=(hash ^ color)*16777619u;
                    check(hash==desert_hashes[n],"Desert Nexus differs from original 1.16.1 pixels");
                }
                check(cpu == expected, "CPU Nexus overlay differs from the expected mask");

                auto gpu_pixels = background;
                hd::SceneScope scope(&gpu::scene());
                check(ui.hd2_details.begin(false, gpu_pixels.data(), width, width, height, height, palette.data()), "GPU setup failed");
                check(gpu::scene().classic_enable169(1, false), "Classic GPU unavailable");
                auto count = gpu::statistics().classic_draws;
                ui.draw_image(&image, gpu_pixels.data(), width, 0);
                check(gpu::statistics().classic_draws == count + 1, "Nexus fell back to CPU");
                ui.hd2_details.finish_gpu();
                auto pixels = gpu132_read_texture(gpu::world_texture(), width, height);
                for (size_t i = 0; i < expected.size(); ++i)
                    check(pixels[i * 4] == expected[i], "GPU Nexus overlay differs from the expected mask");
            }
        }
        auto* idle = ui.create_initial_unit(ui.get_unit_type(UnitTypes::Protoss_Nexus), {1024,1024}, 0);
        check(idle && ui.u_completed(idle), "Missing completed Nexus");
        auto* glow = ui.find_image(idle->sprite,ImageTypes::IMAGEID_Nexus_Overlay,ImageTypes::IMAGEID_Nexus_Overlay);
        check(glow && !ui.i_flag(glow,image_t::flag_hidden), "Completed idle Nexus is missing its crystal glow");
        ui.tileset_img = ui.all_tileset_img.at(5);
        ui.screen_pos = idle->position - xy(width/2,height/2);
        auto idle_body = background;
        ui.draw_image(idle->sprite->main_image,idle_body.data(),width,0);
        auto with_glow = idle_body;
        ui.draw_image(glow,with_glow.data(),width,0);
        check(std::inner_product(idle_body.begin(),idle_body.end(),with_glow.begin(),0,
                 std::plus<int>(),std::not_equal_to<uint8_t>())>1000,"Idle Desert Nexus lost the retail glow");
        close_game();
        gpu::release();
        std::cout << "Passed all five Nexus frames across eight stock tilesets on CPU and " << egl.renderer() << "\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
