// Extract only the frame counts and relative offsets used by the animation tests.
#include "data_loading.h"
#include <iostream>
using namespace bwgame;
using namespace bwgame::data_loading;

int main(int argc, char **argv) {
    if (argc != 4) return 2;
    data_files_loader<> load;
    for (int i = 1; i < argc; ++i) load.add_mpq_file(argv[i]);
    a_vector<uint8_t> names, data;
    load(names, "arr\\images.tbl");
    load(data, "arr\\images.dat");
    const auto types = load_images_dat(data);
    for (const auto &image : types.vec) {
        int kind=-1;
        for (int index : {image.grp_filename_index, image.shield_filename_index, image.attack_filename_index,
                 image.damage_filename_index, image.special_filename_index,
                 image.landing_dust_filename_index, image.lift_off_filename_index}) {
        ++kind;
        if (!index) continue;
        size_t offset = names.at(index * 2) | (names.at(index * 2 + 1) << 8);
        a_string name = "unit\\";
        while (char c = names.at(offset++)) name += c;
        load(data, name);
        data_reader_le table(data.data(), data.data() + data.size());
        std::cout << kind << ' ';
        if (kind==0) {
            std::cout << int(image.id) << ' ' << table.get<uint16_t>() << ' ' << table.get<uint16_t>() << ' ' << table.get<uint16_t>() << '\n';
            continue;
        }
        auto frames = table.get<uint32_t>();
        auto slots = table.get<uint32_t>();
        std::cout << int(image.id) << ' ' << frames << ' ' << slots;
        for (unsigned i = 0; i < frames; ++i) {
            auto pos = table.get<uint32_t>();
            for (unsigned j = 0; j < slots * 2; ++j)
                std::cout << ' ' << int(int8_t(data.at(pos+j)));
        }
        std::cout << '\n';
        }
    }
    return std::cout ? 0 : 1;
}
