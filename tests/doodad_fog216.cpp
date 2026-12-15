// c++ -std=c++17 -Inative-engine tests/doodad_fog216.cpp -o /tmp/doodad_fog216
#include "../native/doodad_fog216.h"
#include <iostream>
#include <stdexcept>

using namespace bwgame;

constexpr uint8_t player = 2, other = 4;

int main() {
    constexpr int width = 12, height = 10, w = 4, h = 3;
    constexpr int first = 1182;
    a_vector<uint8_t> cv5((first+h)*52);
    a_vector<tile_t> tiles(width*height);
    a_vector<tile_id> art(width*height);
    for (int row=0; row<h; ++row) {
        auto* record = cv5.data() + (first+row)*52;
        record[12] = 72; record[14] = w; record[16] = h;
    }
    auto at = [](int x, int y) { return size_t(y)*width+x; };
    auto place = [&](int left, int top) {
        std::fill(tiles.begin(), tiles.end(), tile_t{0,0,tile_t::flag_walkable});
        std::fill(art.begin(), art.end(), tile_id(1,0));
        for (int y=0; y<h; ++y) for (int x=0; x<w; ++x)
            art[at(left+x,top+y)] = tile_id(first+y,x);
        // Two very-high cells can also block sight to the partial cell behind them.
        for (auto p : {at(left+2,top), at(left+3,top), at(left+2,top+1)})
            tiles[p] = {player,player,tile_t::flag_unwalkable};
        tiles[at(left+2,top)].flags |= tile_t::flag_very_high;
        tiles[at(left+2,top+1)].flags |= tile_t::flag_very_high;
    };
    auto softens = [&](int x, int y, uint8_t mask=player) {
        return enclosed_doodad_fog216(cv5,art,tiles,width,height,x,y,mask);
    };
    int checks = 0;
    auto expect = [&](bool ok, const char* message) {
        if (!ok) throw std::runtime_error(message);
        ++checks;
    };
    place(3,3);
    const auto initial = tiles;
    for (int y=0; y<height; ++y) for (int x=0; x<width; ++x) {
        expect(softens(x,y) == bool(tiles[at(x,y)].visible & player), "Unexpected cell corrected");
        expect(!softens(x,y,other), "Another player's sight affected");
        expect(!softens(x,y,0), "Unmasked view affected");
    }
    for (size_t i=0; i<tiles.size(); ++i)
        expect(initial[i].visible == tiles[i].visible && initial[i].explored == tiles[i].explored &&
               initial[i].flags == tiles[i].flags, "Visual test mutated tile state");
    // Every edge/corner must be visible to this player, even off-camera.
    for (int y=2; y<=6; ++y) for (int x=2; x<=7; ++x) {
        if (x!=2 && x!=7 && y!=2 && y!=6) continue;
        auto& t = tiles[at(x,y)];
        t.visible = other;
        expect(softens(5,3), "Unrelated vision mask opened the boundary");
        t.visible = player;
        expect(!softens(5,3), "Explored perimeter treated as visible");
        t.explored = player;
        expect(!softens(5,3), "Unexplored perimeter treated as visible");
        t.visible = t.explored = 0;
    }
    for (auto p : {at(5,3),at(5,4)}) tiles[p].flags &= ~tile_t::flag_very_high;
    expect(!softens(6,3), "Ordinary shadow without sight blocker affected");
    place(3,3);
    tiles[at(6,3)].flags = tile_t::flag_walkable;
    expect(!softens(5,3), "Hidden walkable pocket affected");
    place(3,3);
    art[at(4,4)] = tile_id(first+1,2);
    expect(!softens(5,3), "Overlapping or edited doodad accepted");
    place(3,3);
    for (int y=3; y<3+h; ++y) for (int x=3; x<3+w; ++x)
        tiles[at(x,y)] = {player,player,tile_t::flag_unwalkable | tile_t::flag_very_high};
    expect(!softens(5,3), "Fully concealed doodad affected");
    for (auto xy : {std::pair<int,int>{0,3}, {width-w,3}, {3,0}, {3,height-h}}) {
        place(xy.first,xy.second);
        expect(!softens(xy.first+2,xy.second), "Map edge treated as visible");
    }
    place(3,3);
    art[at(5,3)] = tile_id(100,2);
    expect(!softens(5,3), "Ordinary cliff affected");
    art[at(5,3)] = tile_id(first+h,2);
    expect(!softens(5,3), "Missing CV5 group accepted");
    place(3,3);
    cv5[first*52+14]=17;
    expect(!softens(5,3), "Invalid CV5 width accepted");
    cv5[first*52+14]=w; cv5[first*52+16]=255;
    expect(!softens(5,3), "Invalid CV5 height accepted");
    std::cout << checks << " doodad, boundary, player and visibility checks passed\n";
}
