// Reuse the bounded CASC API fixture, exercising the current production importer.
#define main casc_conflicts169_main
#include "casc_conflicts169.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        check(argc >= 2, "work directory"); fs::path work = argv[1]; fs::create_directories(work);
        const bool probe = argc == 3 && std::string(argv[2]) == "--probe";
        int scenarios = 0, rejected_valid = 0;
        struct Case { std::string low, low_alias, high, destination; };
        const std::vector<Case> cases = {
            {"sd/rez/network.json", "SD/REZ/NETWORK.JSON", "locales/enus/assets/sd/rez/network.json", "classic/rez/network.json"},
            {"sd/music/terran1.wav", "SD/MUSIC/TERRAN1.WAV", "music/terran1.ogg", "classic/music/terran1.wav"},
            {"sd/smk/starintr.webm", "SD/SMK/STARINTR.WEBM", "locales/enus/assets/sd/smk/starintr.webm", "classic-webm/smk/starintr.webm"}
        };
        for (const auto& c : cases) {
            std::vector<Asset> variants = {{c.low, "fallback-one"}, {c.low_alias, "fallback-two"}, {c.high, "winner"}};
            std::vector<int> order = {0, 1, 2};
            do {
                const auto name = "superseded-" + std::to_string(scenarios++);
                assets = base(); for (int index : order) assets.push_back(variants[index]);
                auto result = run(work, name);
                if (probe) { if (!result.success) ++rejected_valid; continue; }
                check(result.success, name + ": " + result.error);
                check(read(work/name/c.destination) == "winner", name + " final highest rank wins");
            } while (std::next_permutation(order.begin(), order.end()));
        }
        if (probe) {
            std::cout << "{\"validOrders\":" << scenarios << ",\"rejectedValidOrders\":" << rejected_valid << "}\n";
            return rejected_valid ? 4 : 0;
        }
        for (int unavailable = 0; unavailable < 2; ++unavailable) {
            std::vector<int> order = {0, 1, 2};
            do {
                const auto name = "selected-conflict-" + std::to_string(scenarios++);
                assets = base();
                std::vector<Asset> variants = {
                    {"sd/rez/network.json", "fallback-one"}, {"SD/REZ/NETWORK.JSON", "fallback-two"},
                    {"locales/enus/assets/sd/rez/network.json", "winner", false}};
                if (!unavailable) variants.pop_back();
                for (int index : order) if (index < int(variants.size())) assets.push_back(variants[index]);
                auto result = run(work, name);
                check(!result.success && result.error.find("conflicting classic paths: classic/rez/network.json") != std::string::npos,
                      name + " selected same-rank payload conflict remains rejected");
                check(!fs::exists(work/name), name + " rejected before writing");
            } while (std::next_permutation(order.begin(), order.end()));
        }
        // A conflict at the final highest rank cannot be erased by a lower
        // rank arriving later, or by another identical winning-rank alias.
        std::vector<int> final_order = {0, 1, 2, 3};
        do {
            const auto name = "winning-conflict-" + std::to_string(scenarios++);
            assets = base();
            std::vector<Asset> variants = {{"sd/music/terran1.wav", "fallback"},
                {"music/terran1.ogg", "winner-one"}, {"MUSIC/TERRAN1.OGG", "winner-two"},
                {"Music/Terran1.ogg", "winner-one"}};
            for (int index : final_order) assets.push_back(variants[index]);
            auto result = run(work, name);
            check(!result.success && result.error.find("conflicting classic paths: classic/music/terran1.wav") != std::string::npos,
                  name + " winning-rank conflict cannot be cleared");
            check(!fs::exists(work/name), name + " rejected before writing");
        } while (std::next_permutation(final_order.begin(), final_order.end()));
        // SD/localized precedence must never hide collisions in raw graphics:
        // both raw assets remain outputs even when Classic conversion picks one.
        assets = base();
        assets.push_back({"locales/enus/assets/rez/network.json", "locale-one"});
        assets.push_back({"LOCALES/ENUS/ASSETS/REZ/NETWORK.JSON", "locale-two"});
        assets.push_back({"locales/enus/assets/sd/rez/network.json", "winner"});
        auto result = run(work, "raw-conflict"); ++scenarios;
        check(!result.success && result.error.find("conflicting graphics paths") != std::string::npos, "raw graphic conflicts remain fatal");
        check(!fs::exists(work/"raw-conflict"), "raw graphic conflicts rejected before writing");
        std::cout << "{\"passed\":true,\"scenarios\":" << scenarios << ",\"checks\":" << checks << "}\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
