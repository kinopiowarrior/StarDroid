// Synthetic classic ramps and a five-frame authored ANIM. No retail artwork required.
#include "native_fixture.h"
#include "async_fixture159.h"

namespace hd = stardroid::remastered::live;

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Pass an empty fixture directory");
        auto f = std::make_unique<Fixture>();
        auto& ui = *f->ui;
        auto& palette = ui.tileset_img.wpe;
        palette.resize(1024);
        for (unsigned i = 0; i < 256; ++i) {
            palette[i * 4] = palette[i * 4 + 1] = palette[i * 4 + 2] = uint8_t(i);
            palette[i * 4 + 3] = 255;
        }
        ui.tileset_img.light_pcx[5].data.assign(256, 200);
        ui.tileset_img.light_pcx[6].data.assign(256, 0);
        ui.build_placement_luts158();
        require(ui.placement_lut158[0][100] == 125 && ui.placement_lut158[1][100] == 75,
                "Footprint must preserve three quarters of its source color");
        ui.build_ghost_luts();
        int expected = ui.nearest_palette_color(84, 127, 92);
        require(ui.ghost_ok[100] == expected, "Building art must preserve four fifths of its color");

        constexpr auto marker = ImageTypes::IMAGEID_Cursor_Marker;
        constexpr unsigned id = unsigned(marker);
        const auto& entry = hd::bodies[id];
        f->game.image_types.vec.resize(id + 1);
        f->game.image_types.vec[id].id = marker;
        f->global.image_grp.resize(id + 1);
        f->global.image_grp[id] = &f->grp;
        f->grp.width = entry.grp_width;
        f->grp.height = entry.grp_height;
        f->grp.frames.resize(entry.frames);
        for (auto& frame : f->grp.frames) {
            frame.offset = {int(entry.grp_width / 2), int(entry.grp_height / 2)};
            frame.size = {1, 1};
            frame.line_data_offset = {0};
            frame.data_container = {0x41, 177};
        }
        auto bytes = async_fixture159::animation(entry.frames, 0xf800);
        std::filesystem::path root(argv[1]);
        std::filesystem::create_directories(root);
        std::ofstream file(root / entry.filename, std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        file.close();
        require(set_hd2_sprites(root.string(), true) == 1, "Marker ANIM failed to import");
        constexpr int size = 96;
        ui.screen_width = ui.screen_height = size;
        ui.prepare_hd2_palette();
        ui.hd2_output_requested = true;
        ui.st.current_frame = 50;
        ui.show_marker({48, 48});
        std::vector<uint8_t> indexed(size * size);
        const auto render = [&](int elapsed) {
            std::fill(indexed.begin(), indexed.end(), 0);
            ui.hd2_details.begin(true, indexed.data(), size, size, size);
            ui.st.current_frame = 50 + elapsed;
            ui.draw_cursor_marker(indexed.data(), size);
            std::vector<uint8_t> base(size * size * 4), output(size * size * 16);
            for (size_t i = 0; i < indexed.size(); ++i)
                std::memcpy(base.data()+4*i, palette.data()+4*indexed[i], 4);
            ui.hd2_details.present(output.data(),size*8,base.data(),size*4,size,size);
            return output;
        };
        const auto first = render(0);
        const auto second = render(1);
        const auto last = render(4); // Fixture's final pose is intentionally empty.
        require(first != second && second != last, "HD marker did not animate");
        require(render(5) == last && ui.marker_start < 0, "Expired marker still painted");
        ui.st.current_frame = 50;
        ui.show_marker({48, 48});
        ui.hd2_output_requested = false;
        const auto classic = render(0);
        require(indexed[49*size+49] == 177 && classic != first, "Classic fallback wrong");
        ui.hd2_output_requested = true;
        f->game.eud_enabled95 = true;
        require(render(0) == classic, "EUD graphic overridden by stock HD artwork");
        std::cout << "Classic placement and animated HD/Classic waypoint passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
