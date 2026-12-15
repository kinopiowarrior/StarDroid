// Exercise replay rule selection via the recorder, parser and match loader.
#include "../native/runtime.cpp"
#include <iostream>

static void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void play(const std::vector<uint8_t>& file, bool ai, bool updated) {
    native_replay::open(file.data(), file.size());
    check(g_ui->game_st.updated_ai193 == ai, "Wrong AI policy for recorded game");
    check(g_ui->game_st.updated_rules194 == updated, "Wrong gameplay rules for recorded game");
    for (int i = 0; i < 24; ++i) native_step();
    check(g_ui->st.current_frame == 24, "Recording did not play to the last frame");
}

int main(int argc, char** argv) {
    try {
        check(argc == 3, "Pass original game data directory and a melee map");
        const std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq");
        open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {1,2};
        int controllers[8] = {1};
        configured_init(640, 480, 0, races, controllers, 2, true, false, false);
        check(g_ui->game_st.updated_rules194, "New live game lost current rules");
        for (int i = 0; i < 24; ++i) native_step();
        auto recording = native_replay::save();
        auto parsed = native_replay::parse(recording.data(), recording.size());
        check(parsed.rules.engine == 194, "Recorder wrote the wrong rules version");
        play(recording, true, true);
        for (unsigned engine : {193, 174}) {
            recording.at(parsed.classicSize + 8) = static_cast<uint8_t>(engine);
            const auto crc = native_save::hash_bytes(recording.data(), recording.size() - 8);
            for (int i = 0; i < 8; ++i)
                recording[recording.size() - 8 + i] = static_cast<uint8_t>(crc >> (i * 8));
            play(recording, engine >= 193, false);
        }
        recording.resize(parsed.classicSize);
        play(recording, false, false);
        std::cout << "PASS live defaults, 194, 193, 174 and footerless Classic replay playback\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
