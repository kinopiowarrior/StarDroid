// Broad actual-asset workload correctness. Deliberately collects no timings.
#define main retained_gpu132_main
#include "native_gpu132.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        need(argc == 2, "Usage: gpu_workload133 PACK");
        std::cout.setf(std::ios::unitbuf);
        Gpu132Egl egl;
        palette.prepare(wpe.data());
        auto pack = hd::read_pack(argv[1]);
        hd::TerrainFile file;
        file.open(std::string(argv[1]) + "/hd2/tileset/jungle.dds.vr4", true);
        auto image = file.decode(17);
        std::vector<hd::Texel> tile(4096);
        for (size_t i = 0; i < tile.size(); ++i)
            tile[i] = {image.rgba[i*4], image.rgba[i*4+1], image.rgba[i*4+2], 255, 0};
        hd::Pose terrain{0, 0, 64, 64, 64, tile.data(), nullptr, hd::next_gpu_identity()};
        std::vector<std::shared_ptr<const hd::Sprite>> army;
        for (unsigned id : {0u, 13u, 36u, 63u, 122u, 145u, 228u, 325u}) {
            auto sprite = pack->get(id, 0, true);
            need(sprite && !sprite->poses.empty(), "Actual workload sprite unavailable");
            army.push_back(std::move(sprite));
        }
        unsigned workloads = 0;
        uint64_t readbacks = 0;
        for (int zoom : {1, 2}) for (bool remastered : {false, true}) {
            const int w = 1040 * zoom, h = 480 * zoom;
            const int shown = hd::hud_visible_rows(h, true);
            hd::LightingFrame lights;
            lights.reset(w*2, h*2);
            for (int i = 0; i < 8*zoom; ++i)
                lights.add({float((i*137+123)%(w*2)), float((i*83+55)%(shown*2)),
                            140, .5f, .7f, 1.f, .9f});
            auto commands = [&](Frame& frame) {
                if (!remastered) {
                    for (int y = 0; y < shown; y += 17)
                        frame.write(3, y, w-6, uint8_t(y));
                    return;
                }
                hd::LightingScope lighting(&lights);
                hd::DrawOptions option;
                option.opaque_terrain = option.flat_terrain_lighting = true;
                for (int y = 0; y < shown; y += 32) for (int x = 0; x < w; x += 32) {
                    for (int row = y; row < std::min(y+32, shown); ++row)
                        frame.write(x, row, std::min(32, w-x), uint8_t(x+y), true);
                    frame.draw(terrain, x, y, option);
                }
                for (int i = 0; i < 48*zoom*zoom; ++i) {
                    const auto& pose = army[i % army.size()]->poses[0];
                    int x = 40 + (i*97)%(w-80), y = 35 + (i*67)%(shown-70);
                    frame.draw(pose, x+3, y+3, {}, false, true);
                    frame.draw(pose, x, y);
                }
            };
            Frame cpu(false, remastered, w, h, shown);
            commands(cpu);
            auto expected = cpu.output();
            auto before = gpu::statistics();
            Frame accelerated(true, remastered, w, h, shown);
            commands(accelerated);
            auto actual = accelerated.output();
            compare("actual-workload-" + std::to_string(zoom) +
                    (remastered ? "-HD" : "-Classic"), expected, actual,
                    remastered ? 3 : 0);
            auto after = gpu::statistics();
            need(after.readback_pixels == before.readback_pixels,
                 "Normal workload used production CPU readback");
            need(after.hd_asset_bytes <= after.hd_asset_limit,
                 "Workload exceeded active HD cache budget");
            if (!remastered)
                need(after.hd_asset_bytes == 0 && after.hd_staging_bytes == 0 &&
                     after.hd_resource_bytes == 0 && after.world_density == 1,
                     "Classic workload retained HD resources");
            readbacks += after.readback_pixels-before.readback_pixels;
            ++workloads;
            std::cout << "WORKLOAD {\"zoom\":" << zoom
                      << ",\"remastered\":" << (remastered ? "true" : "false")
                      << ",\"width\":" << w << ",\"height\":" << h
                      << ",\"drawCalls\":" << after.draws-before.draws
                      << ",\"uploadedBytes\":" << after.uploaded_bytes-before.uploaded_bytes
                      << ",\"readbackPixels\":" << after.readback_pixels-before.readback_pixels
                      << ",\"hdAssetBytes\":" << after.hd_asset_bytes
                      << ",\"worldTargetBytes\":" << after.world_target_bytes << "}\n";
        }
        need(failures == 0, "Workload pixels exceeded the declared tolerance");
        gpu::release();
        std::cout << "RESULT {\"passed\":true,\"checks\":" << checks
                  << ",\"workloads\":" << workloads << ",\"readbackPixels\":" << readbacks
                  << ",\"realGLES\":true,\"timingsCollected\":false,"
                     "\"hardwarePerformanceEvidence\":false}\n";
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
