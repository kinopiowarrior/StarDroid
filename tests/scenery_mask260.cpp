// Compare the production exploration predicate against the PC's returned mask.
#include "../native/scenery_fog260.h"
#include <array>
#include <iostream>

int main() {
    struct Tile { uint8_t explored; };
    std::array<Tile, 16*16> tiles{};
    int x,y,w,h;
    while (std::cin >> x >> y >> w >> h) {
        for (auto& tile : tiles) {
            unsigned value;
            if (!(std::cin >> value) || value > 255) return 2;
            tile.explored = uint8_t(value);
        }
        unsigned mask = 0;
        for (uint8_t player=0; player<8; ++player)
            if (bwgame::scenery_explored260(tiles,16,16,x,y,w,h,uint8_t(1u<<player)))
                mask |= 1u<<player;
        std::cout << mask << '\n';
    }
}
