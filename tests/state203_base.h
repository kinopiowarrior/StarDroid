// Canonical SCRECBIN 0.1 field layout for the offline replay checker.
#pragma once
#include <algorithm>
#include <map>
#include <ostream>
#include <sstream>

namespace state203 {
struct Bytes {
    std::string data;
    void put(uint64_t value, unsigned width) {
        for (unsigned i = 0; i < width; ++i) {
            data.push_back(static_cast<char>(value & 255));
            value >>= 8;
        }
    }
};

static unsigned slot(const bwgame::unit_t* u) {
    if (!u) return 0;
    if (g_ui->st.units_container.allocation_limit <= 1700) return u->index + 1;
    return retail_lan200::retail_tag(g_ui->get_unit_id(u).raw_value) & 8191;
}

static std::string players() {
    const auto& st = g_ui->st;
    Bytes b;
    b.put(8,4);
    for (unsigned p = 0; p < 8; ++p) {
        b.put(p,1);
        b.put(st.current_minerals[p],4);
        b.put(st.current_gas[p],4);
        b.put(st.total_minerals_gathered[p],4);
        b.put(st.total_gas_gathered[p],4);
        for (unsigned r = 0; r < 3; ++r) {
            b.put(st.supply_available[p][r].raw_value,4);
            b.put(st.supply_used[p][r].raw_value,4);
            b.put(g_ui->max_supply95(p,r).raw_value,4);
        }
    }
    return b.data;
}

static std::pair<unsigned,uint64_t> unit_union(const bwgame::unit_t* u) {
    switch (int(u->unit_type->id)) {
    case 7: case 41: case 64: return {1,slot(u->worker.gather_target)};
    case 108: return {1,slot(u->building.silo.nuke)};
    case 134: return {1,slot(u->building.nydus.exit)};
    case 156: return {2,u->building.pylon.psi_field_sprite != nullptr};
    case 1: case 16: case 99: case 100: case 104: return {2,u->ghost.nuke_dot != nullptr};
    }
    uint64_t words = 0;
    if (g_ui->ut_resource(u)) {
        words = uint16_t(u->building.resource.resource_count)
              | (uint64_t(uint8_t(u->building.resource.resource_iscript)) << 16)
              | (uint64_t(u->building.resource.is_being_gathered) << 24);
    } else if (g_ui->unit_is_hatchery(u)) {
        for (unsigned i = 0; i < 4; ++i)
            words |= uint64_t(uint16_t(u->building.hatchery.larva_spawn_side_values[i])) << (16*i);
    } else if (g_ui->ut_powerup(u)) {
        auto xy = u->building.powerup.origin;
        words = uint16_t(xy.x) | (uint64_t(uint16_t(xy.y)) << 16);
    }
    return {0,words};
}

static std::string units() {
    std::vector<const bwgame::unit_t*> live;
    const auto& pool = g_ui->st.units_container;
    for (size_t offset = 0; offset < pool.size; ++offset) {
        auto u = pool.try_get(pool.index_for(offset));
        if (u && u->sprite) live.push_back(u);
    }
    std::sort(live.begin(),live.end(),[](auto a,auto b){return slot(a)<slot(b);});
    Bytes b;
    b.put(live.size(),4);
    for (auto u : live) {
        b.put(slot(u),2); b.put(u->unit_id_generation,1); b.put(int(u->unit_type->id),2);
        b.put(u->owner,1); b.put(u->position.x,2); b.put(u->position.y,2);
        b.put(u->exact_position.x.raw_value,4); b.put(u->exact_position.y.raw_value,4);
        b.put(u->hp.raw_value,4); b.put(u->shield_points.raw_value,4); b.put(u->energy.raw_value,2);
        b.put(int(u->order_type->id),1); b.put(u->order_state,1); b.put(u->order_process_timer,1);
        b.put(slot(u->order_target.unit),2);
        b.put(int16_t(u->order_target.pos.x),4); b.put(int16_t(u->order_target.pos.y),4);
        b.put(u->secondary_order_type ? int(u->secondary_order_type->id) : int(bwgame::Orders::Nothing),1);
        b.put(u->movement_state,1); b.put(u->movement_flags,1); b.put(u->heading.raw_value,1);
        b.put(u->current_speed.raw_value,4); b.put(u->status_flags,4);
        auto value = unit_union(u);
        b.put(value.first,1); b.put(value.second,8);
        b.put(u->carrying_flags,1); b.put(u->remaining_build_time,2);
    }
    return b.data;
}

static std::map<int,std::string> base() {
    Bytes random;
    random.put(g_ui->st.lcg_rand_state,4);
    random.put(g_ui->st.total_random_counts,4);
    random.put(0,4); // Playback is sampled between simulation steps.
    Bytes counts, locations;
    for (auto n : g_ui->st.random_counts) counts.put(n,4);
    locations.put(255,4);
    for (unsigned i=0; i<255; ++i) {
        bwgame::location loc{};
        if (i < g_ui->st.locations.size()) loc = g_ui->st.locations[i];
        locations.put(i+1,1);
        locations.put(loc.area.from.x,4); locations.put(loc.area.from.y,4);
        locations.put(loc.area.to.x,4); locations.put(loc.area.to.y,4);
        locations.put(loc.string_index,2); locations.put(loc.elevation_flags,2);
    }
    return {{1,players()},{2,units()},{3,random.data},{5,counts.data},{6,locations.data}};
}
}
