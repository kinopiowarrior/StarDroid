#include "async_fixture159.h"
#include <iostream>

namespace hd = stardroid::remastered::live;
namespace fixture = async_fixture159;
namespace fs = std::filesystem;

static void check(bool passes, const char* message) {
    if (!passes) throw std::runtime_error(message);
}

static void write_animation(const fs::path& directory, unsigned id, unsigned color) {
    auto bytes = fixture::animation(hd::bodies[id].frames, color);
    std::ofstream file(directory / hd::bodies[id].filename, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
}

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Expected an empty test directory");
        const fs::path root(argv[1]), base = root/"normal", skins = root/"presale";
        fs::create_directories(root);
        check(fs::is_empty(root), "Expected an empty test directory");
        fs::create_directories(base);
        fs::create_directories(skins);
        const unsigned ids[] = {0, 63, 70, 179, 181};
        for (unsigned id : ids) {
            write_animation(base, id, 0xf800);
            write_animation(skins, id, 0x07e0);
        }
        std::ofstream(skins/"main_179.anim", std::ios::trunc) << "incomplete";
        hd::set_memory_profile133(hd::BASE133);
        auto stock = hd::read_pack(base);
        for (unsigned mask = 0; mask < 8; ++mask) {
            check(hd::select_mode(base, true, skins, mask) == 5, "Selection lost stock art");
            auto pack = std::atomic_load(&hd::active_pack);
            for (int pass = 0; pass < 2; ++pass) {
                if (pass == 1) hd::trim_memory133();
                for (unsigned id : ids) {
                    unsigned group = id == 63 ? 1 : id == 70 ? 2 : id == 181 ? 4 : 0;
                    bool changed = (mask & group) != 0;
                    check(pack->structure_slots[id] == changed, "Wrong skin enabled");
                    auto a = stock->get(id, 0, false), b = pack->get(id, 0, false);
                    check(a && b && fixture::equal(*a, *b) != changed, "Wrong decoded frame after selection");
                }
            }
        }
        check(hd::select_mode(base, false) == 5 && !std::atomic_load(&hd::active_pack),
              "Classic retained active HD art");
        std::cout << "PASS all eight building skin combinations, original art, damage fallback and remapping after trim\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
