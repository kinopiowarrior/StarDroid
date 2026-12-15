// Exercise the normal UMS launch and text loader with caller-owned game data.
#define main previous_ums_main
#include "native_ums_integration89.cpp"
#undef main
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    try {
        core89(argv[1]);
        const std::filesystem::path directory(argv[2]);
        std::ifstream manifest(directory / "scenarios.tsv");
        if (!manifest) throw std::runtime_error("Missing map test inventory");
        std::string line;
        int checks = 0;
        while (std::getline(manifest, line)) {
            std::istringstream row(line);
            std::string name, title, edition;
            std::getline(row, name, '\t');
            std::getline(row, title, '\t');
            std::getline(row, edition);
            const std::string filename = (directory / (name + ".scx")).string();
            close_game();
            open_archive(3, filename);
            auto chk = read_asset(3, "staredit/scenario.chk");
            if (title != "reject" && int(stardroid_map116::classify(chk.data(), chk.size())) != std::stoi(edition))
                throw std::runtime_error("Edition mismatch for " + name);
            int races[8] = {1, 2}, controllers[8] = {1};
            bool started = false;
            try {
                configured_init(640, 480, 0, races, controllers, 0, edition != "1", false, false,
                                nullptr, false, false, true);
                started = true;
            } catch (const std::exception& e) {
                if (title != "reject" || std::string(e.what()).find("UNIT record") == std::string::npos) throw;
            }
            if (started && (title == "reject" || g_ui->game_st.scenario_name != title.c_str()))
                throw std::runtime_error("Unexpected native title or admission for " + name);
            if (started) native_step();
            ++checks;
        }
        std::cout << "PASS " << checks << " UMS launches, titles and record checks\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
