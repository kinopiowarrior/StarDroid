// Included inside ui_functions. Keep observations separate from live units so
// a lift-off, capture or destruction outside vision cannot disclose itself.
struct ObservedBuilding197 {
    const unit_type_t* type;
    xy position;
    int owner;
    bool seen;
};
mutable std::map<std::tuple<int,int,int>, ObservedBuilding197> observed_buildings197;
mutable int observed_viewer197 = -1;
mutable int observed_frame197 = -1;
mutable int observed_vision197 = -1;

void clear_observed_buildings197() const {
    observed_buildings197.clear();
    observed_frame197 = -1;
    observed_vision197 = -1;
    observed_viewer197 = -1;
}

void remember_building197(const unit_t* u) const {
    const xy pos = u->sprite->position;
    observed_buildings197[{pos.x, pos.y, int(u->unit_type->id)}] = {u->unit_type, pos, int(u->owner), true};
}

bool building_in_sight197(const unit_t* u) const {
    return fog_player < 0 || own_vision_enabled(u) || (u->sprite->visibility_flags & (1u << fog_player));
}

rect observed_footprint197(const ObservedBuilding197& building) const {
    const xy size = building.type->placement_size;
    const xy first = (building.position - size / 2) / 32;
    return {first, first + xy((size.x + 31) / 32, (size.y + 31) / 32)};
}

bool observed_tiles197(const ObservedBuilding197& building, bool unexplored) const {
    const rect area = observed_footprint197(building);
    const unsigned mask = 1u << fog_player;
    for (int y = std::max(area.from.y, 0); y < std::min(area.to.y, int(game_st.map_tile_height)); ++y) {
        for (int x = std::max(area.from.x, 0); x < std::min(area.to.x, int(game_st.map_tile_width)); ++x) {
            const auto& tile = st.tiles[size_t(y) * game_st.map_tile_width + x];
            if (unexplored ? ((tile.explored & tile.visible & mask) != 0) : ((tile.visible & mask) == 0)) return true;
        }
    }
    return false;
}

void update_observed_buildings197() const {
    if (observed_viewer197 != fog_player || st.current_frame < observed_frame197) clear_observed_buildings197();
    if (fog_player < 0) return;
    const int vision = st.shared_vision[fog_player];
    if (observed_frame197 == st.current_frame && observed_vision197 == vision) return;
    observed_vision197 = vision;
    observed_viewer197 = fog_player;
    observed_frame197 = st.current_frame;
    for (auto& entry : observed_buildings197) entry.second.seen = false;
    for (const auto& units : st.player_units) for (auto* u : ptr(units)) {
        if (u->sprite && (u_grounded_building(u) || ut_resource(u)) && !unit_is_trap(u) &&
            !unit_dying(u) && !s_hidden(u->sprite) && building_in_sight197(u) && !unit_is_undetected(u, fog_player))
            remember_building197(u);
    }
    for (auto it = observed_buildings197.begin(); it != observed_buildings197.end();) {
        if (!it->second.seen && observed_tiles197(it->second, false)) it = observed_buildings197.erase(it);
        else ++it;
    }
}

bool remembered_resource_near197(int x, int y) const {
    for (const auto& entry : observed_buildings197) {
        const auto& building = entry.second;
        if (building.seen || !(ut_resource(building.type) || unit_is_refinery(building.type))) continue;
        const rect box = observed_footprint197(building);
        if (x >= box.from.x - 3 && y >= box.from.y - 3 && x < box.to.x + 3 && y < box.to.y + 3) return true;
    }
    return false;
}

bool remembered_geyser197(xy center) const {
    for (const auto& entry : observed_buildings197) {
        const auto& building = entry.second;
        if (!building.seen && building.type->id == UnitTypes::Resource_Vespene_Geyser && building.position == center) return true;
    }
    return false;
}

// Scenery follows the resources known to this viewer. The same mask is queried
// for the anchor and every tile touched by a scaled animated foliage frame.
std::vector<uint8_t> foliage_resource_tiles198;
void update_foliage_resources198() {
    const int width = int(game_st.map_tile_width), height = int(game_st.map_tile_height);
    foliage_resource_tiles198.assign(size_t(width) * height, 0);
    auto mark = [&](const ObservedBuilding197& building) {
        if (!ut_resource(building.type) && !unit_is_refinery(building.type)) return;
        const auto r = observed_footprint197(building);
        for (int y = std::max(0, r.from.y); y < std::min(height, r.to.y); ++y) {
            for (int x = std::max(0, r.from.x); x < std::min(width, r.to.x); ++x)
                foliage_resource_tiles198[size_t(y) * width + x] = 1;
        }
    };
    if (fog_player >= 0) {
        update_observed_buildings197();
        for (const auto& it : observed_buildings197) mark(it.second);
    } else {
        for (const auto& units : st.player_units) for (auto* unit : ptr(units)) {
            if (unit->sprite && !unit_dying(unit) && !s_hidden(unit->sprite))
                mark({unit->unit_type, unit->sprite->position, int(unit->owner), true});
        }
    }
}
