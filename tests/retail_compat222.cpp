// Build against the previous release to write the compatibility inputs, then
// build against this release and read the same save, replay and simulation checksum.
#define main integration89_main
#include <native_ums_integration89.cpp>
#undef main
static void start_game222() {
    const int races[8]{1, 2}, controllers[8]{1, 2};
    open_archive(3, "app/src/main/assets/native/weave.scx");
    configured_init(640, 480, 0, races, controllers, 1, true, false, false, nullptr, false, false);
}
static std::vector<uint8_t> read222(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    need89(stream.good(), "Missing previous-release fixture");
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}
int main(int argc, char** argv) {
    try {
        need89(argc == 4, "Usage: test CORE_DIRECTORY write|read DIRECTORY");
        core89(argv[1]);
        const std::string dir = std::string(argv[3]) + "/";
        start_game222();
        if (std::string(argv[2]) == "write") {
            need89(native_replay::ENGINE == 221, "Use the 1.9.40 source to generate the fixture");
            for (int i = 0; i != 300; ++i) native_step();
            auto write = [&](const char* name, const std::vector<uint8_t>& bytes) {
                std::ofstream out(dir + name, std::ios::binary);
                out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
                need89(out.good(), "Could not write compatibility fixture");
            };
            write("previous.sav", save_game());
            write("previous.rep", native_replay::save());
            std::ofstream hash(dir + "checksum.txt");
            hash << sim_checksum(g_ui->st) << '\n';
            need89(hash.good(), "Could not write reference checksum");
            return 0;
        }
        need89(std::string(argv[2]) == "read", "Unknown operation");
        unsigned expected{};
        std::ifstream hash(dir + "checksum.txt");
        need89(bool(hash >> expected), "Missing reference checksum");
        auto saved = read222(dir + "previous.sav"), replay = read222(dir + "previous.rep");
        restore_game(saved);
        need89(g_ui->st.current_frame == 300 && sim_checksum(g_ui->st) == expected, "Old save diverged");
        #ifdef EXPECT_RULES222
        need89(!g_ui->game_st.retail_parity222, "Old save enabled new simulation rules");
        auto continued=save_game();
        start_game222();
        need89(g_ui->game_st.retail_parity222, "New match did not enable current rules");
        restore_game(continued);
        need89(!g_ui->game_st.retail_parity222, "Resaved world lost its original rules");
#endif
        native_replay::open(replay.data(), replay.size());
        need89(native_replay::playing.rules.engine == 221, "Wrong replay engine");
        g_ui->paused = false;
        g_ui->playback100.paused = false;
        for (int i = 0; i != 300; ++i) native_replay::step();
        need89(g_ui->st.current_frame == 300 && sim_checksum(g_ui->st) == expected, "Old replay diverged");
        std::cout << "PASS 1.9.40 save migration and replay at frame 300 against the original checksum\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
