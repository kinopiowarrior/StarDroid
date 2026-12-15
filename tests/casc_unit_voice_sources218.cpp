// Use the actual CASC importer and its bounded synthetic storage provider.
#define main original_casc_import_checks
#include "casc_conflicts169.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        if (argc != 2) throw std::runtime_error("expected temporary work directory");
        const fs::path work = argv[1], output = work/"mixed", input = work/"input";
        fs::create_directories(input);
        std::ofstream(input/".build.info") << "Active!DEC:1|Tags!STRING:0\n1|enUS text deDE speech\n";
        assets = base();
        assets.insert(assets.end(), {
            {"locales/enUS/assets/sound/terran/marine/tmawht03.wav", "english"},
            {"Locales\\deDE\\Assets\\SD\\Sound\\Terran\\Marine\\TmaWht03.OGG", "german-sd"},
            {"locales/deDE/assets/sound/terran/marine/tmawht03.wav", "german-modern"},
            {"sd/sound/terran/marine/tmawht03.wav", "shared"},
            {"locales/deDE/assets/hd2/sound/protoss/zealot/pzewht00.ogg", "german-zealot"},
            {"sd/sound/terran/ghost/ghost.wav", "unlocalized-fallback"},
            {"locales/deDE/assets/sound/terran/ghost/ghost.ogg", "unavailable", false},
            {"locales/deDE/assets/campaign/terran/t1.wav", "story"},
            {"locales/deDE/assets/sound/test\nrow.ogg", "invalid-tsv-row"},
            {"locales/deDE/assets/sound/test\tcolumn.ogg", "invalid-tsv-column"}
        });
        const fs::path list = "classic/stardroid-unit-voice-sources.tsv";
        auto successful = stardroid::remastered::import_installation(input.string(), output.string(), {});
        check(successful.success, successful.error);
        check(read(output/list) == "sound/protoss/zealot/pzewht00.wav\tdede\nsound/terran/marine/tmawht03.wav\tdede\n",
              "only winners have provenance; sound paths are canonical and sorted");
        check(read(output/"classic/sound/terran/marine/tmawht03.wav") == "german-sd", "German SD Ogg source won");
        check(read(output/"classic/sound/protoss/zealot/pzewht00.wav") == "german-zealot", "German HD2 Ogg source won");
        check(read(output/"classic/sound/terran/ghost/ghost.wav") == "unlocalized-fallback", "unlocalized winning fallback preserved");
        check(read(output/"locales/enus/assets/sound/terran/marine/tmawht03.wav") == "english", "other-language loose source remains intact");
        auto cancel = [](size_t, size_t, uint64_t, uint64_t, const std::string& name) { return name != "Graphics imported"; };
        auto aborted = stardroid::remastered::import_installation(input.string(), (work/"cancel").string(), cancel);
        check(aborted.cancelled && !fs::exists(work/"cancel"/list), "cancellation emits no source list");
        assets.push_back({"locales/deDE/assets/sound/test2.ogg", "broken", true, false, false, 1});
        auto failed = stardroid::remastered::import_installation(input.string(), (work/"corrupt").string(), {});
        check(!failed.success && !fs::exists(work/"corrupt"/list), "damaged recording emits no source list");
        std::cout << "PASS source provenance, fallback, path safety, cancellation and strict input verification\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
    return 0;
}
