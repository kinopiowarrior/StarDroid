#include "../native/remastered/terrain.h"
#include <iostream>
#include <stdexcept>

namespace hd = stardroid::remastered::live;

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) return 2;
    hd::TerrainFoliage scenery;
    scenery.load(argv[1], "platform");
    if (!scenery.enabled()) throw std::runtime_error("Test scenery failed to load");

    constexpr int width = 192, height = 128;
    std::array<uint8_t,1024> wpe{};
    for (int i=0; i<256; ++i) std::fill_n(&wpe[i*4], 3, uint8_t(i));
    hd::Palette palette;
    palette.prepare(wpe.data());
    const auto render = [&](int tile, uint32_t frame) {
        hd::DetailPlane detail;
        std::vector<uint8_t> index(width*height), base(width*height*4), rgba(width*height*16);
        detail.begin(true, index.data(), width, width, height);
        scenery.draw(frame, 96*32, 109*32, [tile](int, int) { return tile; }, detail,
                     palette, wpe.data(), index.data(), width, width, height);
        detail.present(rgba.data(), width*8, base.data(), width*4, width, height);
        return rgba;
    };
    const auto empty = render(119, 0);
    if (scenery.last_draws() != 0) throw std::runtime_error("Padding bit selected a scenery type");
    const auto debris = render(117, 0);
    if (debris == empty || render(117, 5) != debris || render(117, UINT32_MAX) != debris)
        throw std::runtime_error("Stationary debris changed variant over time");
    const auto first = render(118, 0);
    if (first == empty || render(118, 4) != first || render(118, 5) == first)
        throw std::runtime_error("5 FPS scenery failed its first authored frame boundary");
    if (render(118, 20) != first || render(118, 0) != first)
        throw std::runtime_error("Scenery failed to wrap or rewind");
    if (argc == 3) {
        // The terran12 starting squad stands on this Space Platform floor. The
        // installed table permits four one-frame debris types on these tiles.
        scenery.load(argv[2], "platform");
        if (!scenery.enabled()) throw std::runtime_error("Installed Space Platform scenery unavailable");
        for (int tile : {117, 118}) {
            const auto reference = render(tile, 0);
            for (int frame=1; frame<=32; ++frame) {
                if (render(tile, frame) != reference)
                    throw std::runtime_error("Unexpected animation on the starting platform floor");
            }
        }
        std::cout << "PASS: original Space Platform debris stays static over 32 frames\n";
    }
    std::cout << "PASS: high-bit and low-bit eligibility, tail padding, stationary debris, 5 FPS animation, wrap and rewind\n";
}
