// A partial installation can list remote files alongside usable local assets.
#define main conflicts_fixture_main
#include "casc_conflicts169.cpp"
#undef main
#include "../native/remastered/terrain.h"

namespace hd = stardroid::remastered::live;

int main(int argc, char** argv) {
    try {
        check(argc == 3, "Supply a temporary directory and generated HD textures");
        const fs::path work(argv[1]);
        const std::string effect = "hd2/effect/water_normal_1.dds.grp";
        const std::string speech = "/assets/sd/campaign/terran/terran01/staredit/wav/line.wav";
        auto water_assets = [&](bool available) {
            assets = base();
            const std::string tileset = "hd2/tileset/badlands.dds.vr4";
            for (auto& asset : assets)
                if (asset.name == tileset) asset.bytes = read(fs::path(argv[2])/tileset);
            for (const std::string& name : {"hd2/tileset/badlands.tmsk", "hd2/tileset/badlands_mask.dds.grp",
                     "hd2/effect/water_normal_1.dds.grp", "hd2/effect/water_normal_2.dds.grp"}) {
                assets.push_back({name, read(fs::path(argv[2])/name), name != effect || available});
            }
        };
        water_assets(false);
        assets.push_back({"hd2/anim/carbot/unused.anim", "alternate skin", false});
        assets.push_back({"locales/ptbr" + speech, "pt", false});
        assets.push_back({"locales/enus" + speech, "en"});
        auto partial = run(work, "partial", "ptBR");
        check(partial.success, partial.error);
        check(!fs::exists(work/"partial"/effect), "Unavailable effect was published");
        check(read(work/"partial"/"main_000.anim") == "unit-sprite", "Required unit lost");
        check(read(work/"partial"/("locales/enus" + speech)) == "en", "Available fallback language lost");

        hd::Terrain terrain;
        terrain.select((work/"partial").string(), 0);
        check(terrain.tile_count() && !terrain.water_enabled(), "Missing normal map disabled the terrain");
        std::array<uint8_t, 1024> wpe{};
        for (unsigned i = 0; i < 256; ++i) wpe[i*4] = wpe[i*4+1] = wpe[i*4+2] = uint8_t(i);
        hd::Palette palette;
        palette.prepare(wpe.data());
        std::vector<uint8_t> indexed(32 * 32);
        hd::DetailPlane plane;
        check(plane.begin(true, indexed.data(), 32, 32, 32), "Terrain surface initialization failed");
        terrain.begin_frame(7, 0, 0);
        check(terrain.draw(0, false, 0, 0, 32, 32, plane, palette, wpe.data(), indexed.data(), 32, 32, 32),
            "Base HD tile did not draw without its animated water normal map");

        water_assets(true);
        check(run(work, "complete").success, "Fully installed effect failed");
        check(read(work/"complete"/effect) == read(fs::path(argv[2])/effect), "Fully installed effect changed");
        terrain.select((work/"complete").string(), 0);
        check(terrain.water_enabled(), "Complete normal maps did not enable animated water");

        for (const std::string& required : {"images.rel", "hd2/tileset/ice.dds.vr4", "hd2/anim/main_000.anim"}) {
            assets = base();
            auto missing = std::find_if(assets.begin(), assets.end(),
                [&](const Asset& asset){return asset.name == required;});
            check(missing != assets.end(), "Invalid required-file fixture");
            missing->available = false;
            const std::string case_name = "required-" + fs::path(required).filename().string();
            check(!run(work, case_name).success, "Missing core data passed: " + required);
            check(!fs::exists(work/case_name), "Incomplete core data was written");
        }

        // A catalog alias can satisfy a required logical path even if the
        // other spelling has not been downloaded.
        for (bool unavailable_first : {false, true}) {
            assets = base();
            Asset missing = {"IMAGES.REL", "another catalog entry", false};
            if (unavailable_first) assets.insert(assets.begin(), missing);
            else assets.push_back(missing);
            check(run(work, unavailable_first ? "alias-first" : "alias-last").success, "Uninstalled alias hid local data");
        }
        assets = base();
        Asset damaged = {effect, "truncated"};
        damaged.size_delta = 1;
        assets.push_back(damaged);
        check(!run(work, "damaged").success, "Downloaded but damaged effect was silently accepted");
        std::cout << "PASS missing optional effects, skin, and language; rendered static HD terrain without water normal and enabled water with complete normals; 3 required gates; both alias orders; strict read errors\n";
    } catch (const std::exception& e) {std::cerr << e.what() << '\n'; return 1;}
}
