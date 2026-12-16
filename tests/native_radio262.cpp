// Use the same archive slots, lookup and audio path as NativeSurface.
#include "../native/runtime.cpp"
#include <iostream>

static void require262(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}

int main(int argc, char** argv) {
    try {
        require262(argc == 2, "Expected the directory prepared by RadioImport262");
        std::string root = argv[1], path = "music/radiofreezerg.wav";
        require262(!has_radio_track262(), "Enabled without music");
        open_archive(5, root + "/without.mpq");
        open_archive(6, root + "/without.mpq");
        require262(!has_radio_track262(), "Ordinary music enabled the cheat");
        open_archive(6, root + "/with.mpq");
        require262(has_radio_track262(), "Expansion track missed");
        auto expansion = read_asset(6, path);
        require262(!expansion.empty(), "Missing radio payload");
        open_archive(6, root + "/without.mpq");
        require262(!has_radio_track262(), "Stale lookup after changing archives");
        open_archive(5, root + "/with.mpq");
        require262(has_radio_track262() && read_asset(6, path).empty(), "Base fallback unavailable");
        require262(read_asset(5, path) == expansion, "Different fallback data");
        auto clip = naudio::wav(expansion.data(), expansion.size());
        require262(clip && clip->channels && clip->pcm.size() > 4096, "Radio decode failed");
        naudio::clear();
        naudio::paused = false;
        naudio::music = .65f;
        require262(naudio::play_clip(clip, 63), "Could not start radio");
        naudio::voices[63].position = double(clip->pcm.size() / clip->channels / 2);
        int16_t output[4096]{};
        naudio::mix(output, 2048, 48000);
        require262(std::any_of(std::begin(output), std::end(output), [](int16_t v){ return v != 0; }),
                   "Radio mixed to silence");
        open_archive(5, "");
        open_archive(6, "");
        require262(!has_radio_track262(), "Radio persisted after archives closed");
        std::cout << "PASS Radio Free Zerg: both slots, missing song, archive replacement, decode and 48 kHz mix\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
