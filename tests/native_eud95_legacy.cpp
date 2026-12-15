// Compile this exporter against an untouched build94 runtime. The resulting
// schema7 save is independent of the candidate's encoder and migration code.
#include STARDROID_BASELINE_RUNTIME
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    try {
        if (argc != 4) return 2;
        const std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq");
        open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {1,1,1,1,1,1,1,1};
        int controllers[8] = {1,0,0,0,0,0,0,0};
        configured_init(640,480,0,races,controllers,2,true,false,false,nullptr,false,false,true);
        for (int frame = 0; frame != 120; ++frame) native_step();
        auto bytes = save_game();
        if (bytes.size() < 16 || bytes[8] != 7) throw std::runtime_error("Baseline did not export schema7");
        std::ofstream out(argv[3], std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        if (!out) throw std::runtime_error("Cannot write independent schema7 fixture");
        std::ofstream continuation(std::string(argv[3]) + ".continuation");
        for (int frame = 0; frame != 241; ++frame) {
            continuation << g_ui->st.current_frame << ' ' << bwgame::sim_checksum(g_ui->st)
                         << ' ' << g_ui->st.current_minerals[0] << ' ' << g_ui->st.current_gas[0]
                         << ' ' << g_campaign->countdown_ms << '\n';
            if (frame != 240) native_step();
        }
        if (!continuation) throw std::runtime_error("Cannot write schema7 continuation proof");
        close_game();
        std::cout << "PASS independent unchanged-build94 schema7 export and240-frame continuation\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
