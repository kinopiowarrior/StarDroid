#pragma once
#include <fstream>
#include <iterator>

// Called after the campaign cases in both real binaries. Campaigns disable
// recording, so make a short skirmish recording using the bundled test map.
static void check_chrysalis_replay_compatibility(bool baseline, const std::string& map,
                                                const std::string& old_recording) {
    const unsigned expected_engine = baseline ? 117 : 123;
    if (native_replay::ENGINE != expected_engine) throw std::runtime_error("Unexpected replay engine");
    close_game();
    open_archive(3, map);
    int races[8] = {1, 1};
    int controllers[8] = {1, 2};
    configured_init(640, 480, 0, races, controllers, 1, true, false, false);
    for (int i = 0; i < 12; ++i) native_step();
    const auto frame = g_ui->st.current_frame;
    const auto recorded = native_replay::save();
    const auto parsed = native_replay::parse(recorded.data(), recorded.size());
    if (!parsed.rules.present || parsed.frames != frame) throw std::runtime_error("Invalid skirmish recording");

    if (baseline) {
        std::ofstream output(old_recording, std::ios::binary);
        output.write(reinterpret_cast<const char*>(recorded.data()), recorded.size());
        output.close();
        if (!output) throw std::runtime_error("Unable to export 1.5.2 recording");
        return;
    }

    std::ifstream input(old_recording, std::ios::binary);
    if (!input) throw std::runtime_error("Missing original 1.5.2 recording");
    const std::vector<uint8_t> previous{std::istreambuf_iterator<char>(input), {}};
    const auto before = save_game();
    bool rejected = false;
    try {
        native_replay::open(previous.data(), previous.size());
    } catch (const std::exception& error) {
        rejected = std::string(error.what()).find("different version") != std::string::npos;
    }
    if (!rejected || native_replay::is_active() || save_game() != before)
        throw std::runtime_error("Opening an old replay should reject it and preserve the current game");

    const auto expected = bwgame::sim_checksum(g_ui->st);
    native_replay::open(recorded.data(), recorded.size());
    if (!native_replay::is_active()) throw std::runtime_error("Could not open current replay");
    for (int i = 0; i < frame; ++i) native_step();
    if (g_ui->st.current_frame != frame || bwgame::sim_checksum(g_ui->st) != expected)
        throw std::runtime_error("Current replay diverged during playback");
    std::cout << "PASS replay engine 123 roundtrip; genuine 1.5.2 replay rejected before world mutation\n";
}
