// Standalone catalog tests. Single-height connected lanes use the normal pixel
// metric; a separate inaccessible lane exercises the path constraint.
// c++ -std=c++17 -Inative-engine tests/native_resource_catalog208.cpp -o /tmp/catalog208
#include "util.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <memory>
#include <vector>
using bwgame::xy;


template<typename T> using a_vector = std::vector<T>;
struct sprite_t { xy position; };
struct unit_t {
    sprite_t body;
    sprite_t* sprite = &body;
    bool mineral;
    struct { struct { int resource_count; } resource; } building;
};
struct world {
    struct { std::array<xy,12> start_locations{}; std::vector<xy> resource_area_positions208; } game_st;
    std::vector<std::unique_ptr<unit_t>> units;
    struct { std::vector<unit_t*> visible_units; } st;
    const auto& ptr(const std::vector<unit_t*>& v) const {return v;}
    bool is_in_map_bounds(xy p) const {return p.x >= 0 && p.x < 8192 && p.y >= 0 && p.y < 8192;}
    bool unit_dying(const unit_t*) const {return false;}
    bool ut_resource(const unit_t*) const {return true;}
    bool unit_is_mineral_field(const unit_t* u) const {return u->mineral;}
    int get_ground_height_at(xy p) const {return p.y >= 6400;}
    int xy_length(xy p) const {return std::max(std::abs(p.x), std::abs(p.y));}
    int ai_ground_tiles208(xy a, xy b) const {
        if ((a.x < 6000) != (b.x < 6000)) return 9999;
        return xy_length(a-b)/32;
    }
    unit_t* add(int x, int y, int amount, bool mineral = true) {
        auto u=std::make_unique<unit_t>(); u->body.position={x,y};u->mineral=mineral;
        u->building.resource.resource_count=amount;st.visible_units.push_back(u.get());
        units.push_back(std::move(u));return st.visible_units.back();
    }
    #include "resource_areas208.h"
};

int main() {
    world map;
    // Sparse starting slots retain slot order, including a start without deposits.
    map.game_st.start_locations[5]={200,200};map.game_st.start_locations[1]={4000,3100};
    map.game_st.start_locations[9]={7000,1000};
    map.add(310,200,1500); // belongs to the second start, supplies no expansion
    map.add(3200,1000,2000);map.add(3300,1000,5000,false);
    map.add(1500,1000,5000,false);map.add(1550,1000,2000);map.add(1600,1000,2000);
    map.add(1100,3600,2000);map.add(1200,3600,2000);
    map.build_campaign_resource_areas208();
    assert((map.game_st.resource_area_positions208==std::vector<xy>{{4000,3100},{200,200},{1550,1000},{3250,1000},{1150,3600}}));

    world terrain;
    terrain.add(5900,3000,1500);terrain.add(6050,3000,1500); // opposite sides of impassable barrier
    terrain.add(1400,6350,1500);terrain.add(1400,6450,1500); // different terrain heights
    terrain.build_campaign_resource_areas208();
    assert((terrain.game_st.resource_area_positions208==std::vector<xy>{{5900,3000},{6050,3000},{1400,6350},{1400,6450}}));

    // The second gas seed was consumed by the first site. Its unclaimed fringe
    // must still be considered in the gas pass, ahead of an independent mineral site.
    world fringe;
    fringe.add(1000,1000,5000,false);fringe.add(1640,1000,5000,false);
    for (int i=0;i<5;++i) fringe.add(900+i*12,1000,1500);
    fringe.add(2110,1000,200);fringe.add(3500,1000,1500);fringe.add(3550,1000,1500);
    fringe.build_campaign_resource_areas208();
    assert((fringe.game_st.resource_area_positions208==std::vector<xy>{{1270,1000},{2110,1000},{3525,1000}}));
    std::cout << "PASS sparse player slots, gas priority and sorting, stable ties, mineral-only sites, occupied starts, crossing height/connectivity boundaries, and overlapping candidate fringe\n";
}
