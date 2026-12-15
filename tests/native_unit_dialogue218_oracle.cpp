// Optional check against the caller's installed data. Use the engine's parsers
// and string-table lookup directly, independently of the Java importer's offsets.
#include "bwgame.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

using namespace bwgame;

static a_vector<uint8_t> read_file(const char* path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Could not open stock data table");
    return {std::istreambuf_iterator<char>(file), {}};
}

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    auto units = data_loading::load_units_dat(read_file(argv[1]));
    auto sounds = data_loading::load_sfxdata_dat(read_file(argv[2]));
    string_table_data names;
    names.data = read_file(argv[3]);
    std::set<std::string> result;
    auto add = [&](int first, int last) {
        if (first <= 0 || last <= 0) return;
        for (int id = std::min(first, last); id <= std::max(first, last); ++id) {
            const auto& sound = sounds.vec.at(id);
            if (!(sound.flags & 2)) continue;
            auto original = names[sound.filename_index];
            if (original.empty()) continue;
            std::string path(original.begin(), original.end());
            for (char& ch : path) {
                if (ch == '\\') ch = '/';
                else if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
            }
            result.insert("sound/" + path);
        }
    };
    for (int i = 0; i < 106; ++i) {
        const auto& unit = units.vec.at(i);
        add(unit.ready_sound, unit.ready_sound);
        add(unit.first_what_sound, unit.last_what_sound);
        add(unit.first_pissed_sound, unit.last_pissed_sound);
        add(unit.first_yes_sound, unit.last_yes_sound);
    }
    for (const std::string& path : result) std::cout << path << "\n";
}
