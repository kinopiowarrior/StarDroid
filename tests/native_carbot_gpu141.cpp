// Reuse the established production CPU/GLES pixel oracle with Cartooned data.
#define main inherited_gpu132_main
#include "native_gpu132.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        std::cout.setf(std::ios::unitbuf);
        need(argc == 2, "Usage: carbot-gpu141 CARBOT_VIEW");
        Gpu132Egl egl;
        palette.prepare(wpe.data());
        actual_assets(argv[1]);
        auto pack = hd::read_pack(argv[1]);
        unsigned shadows = 0;
        for (unsigned id = 0; id < hd::body_count; ++id) {
            if (!pack->hidden_shadows141[id]) continue;
            ++shadows;
            auto art = pack->get(id, 0, false);
            need(art && art->poses.size() == 1 && art->poses[0].empty(), "Hidden shadow gained a pose");
            Frame baseline(false, true);
            const auto untouched = baseline.output();
            Frame cpu(false, true); cpu.draw(art->poses[0], 35, 30, {}, false, true);
            compare("hidden-shadow-CPU-" + std::to_string(id), untouched, cpu.output(), 0);
            Frame accelerated(true, true); accelerated.draw(art->poses[0], 35, 30, {}, false, true);
            compare("hidden-shadow-GLES-" + std::to_string(id), untouched, accelerated.output(), 0);
        }
        need(shadows == 35, "Expected the actual Cartooned shadow omissions");
        gpu::release();
        std::cout << "RESULT {\"passed\":" << (failures ? "false" : "true")
                  << ",\"checks\":" << checks << ",\"cases\":" << cases
                  << ",\"hiddenShadows\":" << shadows << ",\"actualSpriteImages\":12,\"tilesets\":8"
                  << ",\"renderer\":\"" << egl.renderer() << "\",\"glVersion\":\"" << egl.version()
                  << "\",\"realGLES\":true,\"hardwarePerformanceEvidence\":false}\n";
        return failures ? 1 : 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; gpu::release(); return 1;
    }
}
