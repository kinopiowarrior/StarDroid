// Included inside campaign_ai. Improved skirmish tactics use ordinary game orders.
bool ai_fallback_position217(unit_t* unit, const unit_t* threat, const unit_type_t* mobile, xy& destination) {
    const xy away = unit->position - threat->position;
    if (away == xy()) return false;
    // Try directly away, then the two diagonals. A near shoulder is preferable
    // to a long detour behind a wall or a move into an impassable footprint.
    const xy side(-away.y, away.x);
    for (int distance : {144, 96}) {
        for (xy direction : {away, away + side, away - side}) {
            const int length = xy_length(direction);
            const xy step(direction.x * distance / length, direction.y * distance / length);
            const xy at = unit->position + step;
            if (!is_in_map_bounds(at) || !unit_type_can_fit_at(mobile, at)
                || !unit_type_can_fit_at(mobile, unit->position + step / 2)
                || is_blocked(unit, at).first || !is_reachable(unit->position, at)) continue;
            destination = at;
            return true;
        }
    }
    return false;
}

bool ai_tank_maneuver217(unit_t* tank, unit_t* threat) {
    if (!threat || !tank->order_queue.empty()) return false;
    const auto order = tank->order_type->id;
    if (!ai_idle(tank) && order != Orders::AttackMove && order != Orders::AttackUnit
        && order != Orders::AttackFixedRange && order != Orders::MoveToAttack) return false;
    const bool deployed = unit_is_sieged_tank(tank);
    auto* gunner = unit_attacking_unit(tank);
    // Mobile tanks take their available shot. Moving on a loaded gun every
    // tick would let short-ranged enemies chase them without taking damage.
    if (!deployed && !gunner->ground_weapon_cooldown && !tank->ground_weapon_cooldown) return true;
    xy destination;
    if (!ai_fallback_position217(tank, threat, get_unit_type(UnitTypes::Terran_Siege_Tank_Tank_Mode), destination))
        return !deployed;
    const xy objective = tank->order_target.pos;
    ai_order_assault158(tank, get_order_type(Orders::Move), destination);
    if (order == Orders::AttackMove)
        set_queued_order(tank, false, get_order_type(Orders::AttackMove), {objective, nullptr});
    return true;
}

bool ai_vulture_mine217(unit_t* vulture) {
    if (!vulture->order_queue.empty() || !unit_can_use_tech(vulture, get_tech_type(TechTypes::Spider_Mines))) return false;
    // Mines trigger on mobile ground units except hovering targets. Check
    // visibility before choosing a position and ignore friendly/allied units.
    unit_t* target = nullptr;
    int nearest = 225;
    for (auto* enemy : find_units(square_at(vulture->position, 256))) {
        if (!ai_spell_enemy(vulture, enemy) || u_flying(enemy) || ut_building(enemy) || enemy->unit_type->unknown1 == 0xc1)
            continue;
        const int distance = units_distance(vulture, enemy);
        if (distance < nearest) { nearest = distance; target = enemy; }
    }
    if (!target) return false;
    const xy toward = target->position - vulture->position;
    const int length = xy_length(toward);
    if (!length) return false;
    const int step = std::min(32, length);
    const xy site = vulture->position + xy(toward.x * step / length, toward.y * step / length);
    if (!unit_type_can_fit_at(get_unit_type(UnitTypes::Terran_Vulture_Spider_Mine), site)
        || !is_reachable(vulture->position, site)) return false;
    // Active orders reserve their site immediately, before the mine sprite
    // exists. A whole group entering range should not stack charges.
    for (auto* ally : find_units(square_at(site, 128))) {
        if (unit_dying(ally) || unit_target_is_enemy(vulture, ally)) continue;
        if (unit_is(ally, UnitTypes::Terran_Vulture_Spider_Mine) && xy_length(ally->position - site) <= 96) return false;
        if (ally->order_type->id == Orders::PlaceMine && xy_length(ally->order_target.pos - site) <= 96) return false;
    }
    const auto order = vulture->order_type->id;
    const auto original = vulture->order_target;
    action_functions actions(st, ai_actions);
    actions.action_select(vulture->owner, vulture);
    if (!actions.action_order(vulture->owner, get_order_type(Orders::PlaceMine), site, nullptr, nullptr, false)) return false;
    if (order == Orders::AttackMove || order == Orders::AttackUnit || order == Orders::HoldPosition)
        set_queued_order(vulture, false, get_order_type(order), {original.pos, original.unit});
    return true;
}
