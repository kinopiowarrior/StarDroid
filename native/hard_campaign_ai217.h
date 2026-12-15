// Included inside campaign_ai. Extra pressure uses troops that already exist.
bool hard_campaign_ai217 = false;

bool hard_campaign_troop217(int owner, unit_t* u) {
    return u->sprite && !unit_dying(u) && u_completed(u) && u_can_move(u)
        && !ut_worker(u) && !ut_building(u) && !ut_turret(u) && !ut_hero(u)
        && !u_invincible(u) && !u_hallucination(u) && !u_loaded(u) && !us_hidden(u)
        && !unit_is_fighter(u) && !u_burrowed(u) && !unit_is_disabled(u)
        && (unit_or_subunit_ground_weapon(u) || unit_or_subunit_air_weapon(u) ||
            unit_is_carrier(u) || unit_is_reaver(u))
        && ai_melee_idle115(u) && !u->order_target.unit && u->order_queue.empty()
        && !u_order_not_interruptible(u) && !u_iscript_nobrk(u)
        && !ai_attacking_any115(owner,u) && !ai_defence_reserved97(owner,u)
        && !ai_assault_member158(owner,u) && !ai_lifting(owner,u);
}

bool hard_campaign_sortie217(int owner, unit_t* depot, bool raid) {
    const int town_index = ai_unit_town(owner,depot);
    const auto& home = ai_town(owner,town_index);
    if (!home.active) return false;

    // The nearby-defenders checkbox also governs this faster response. Raids
    // prefer a sighted enemy base. A starting marker may be scouted until
    // explored; it is map geometry, independent of the player's live position.
    unit_t* target = nullptr;
    auto distance = [&](unit_t* u) { return xy_length(u->position-depot->position); };
    for (auto* enemy : ptr(st.player_units[my_player])) {
        if (!enemy->sprite || unit_dying(enemy) || ut_turret(enemy) || u_invincible(enemy)
            || us_hidden(enemy) || u_loaded(enemy) || !unit_target_is_enemy(depot,enemy)
            || !unit_can_see_target(depot,enemy) || (!raid && distance(enemy)>512)) continue;
        if (!target || (raid && ut_building(enemy)!=ut_building(target) ? ut_building(enemy)
                : distance(enemy)<distance(target))) target=enemy;
    }
    xy destination;
    if (target) destination=target->position;
    else {
        if (!raid) return false;
        destination=game_st.start_locations[my_player];
        if (destination==xy{} || unit_position_is_explored(depot,destination)) return false;
    }

    a_vector<unit_t*> available;
    // Troops assigned to another town or reserved in the script's pending
    // wave cannot be borrowed, even if they have yet to receive their order.
    std::array<int,228> reserved = home.wave;
    if (raid) for (size_t i=0;i<reserved.size();++i) reserved[i]=std::max(reserved[i],home.defence[i]);
    for (auto* u : ptr(st.player_units[owner])) {
        if (units_distance(u,depot)>768 || ai_unit_town(owner,u)!=town_index
            || !hard_campaign_troop217(owner,u)) continue;
        int type=int(u->unit_type->id);
        if (reserved[type]>0) { --reserved[type]; continue; }
        if ((!u_flying(u) && !is_reachable(u,destination)) || (target && !unit_can_attack_target(u,target))) continue;
        available.push_back(u);
    }
    std::stable_sort(available.begin(),available.end(),[&](auto* a,auto* b) {
        return xy_length(a->position-destination)<xy_length(b->position-destination);
    });
    // A defensive response stays at home. On offense, send at most half of
    // the free force, require a useful group and leave a local garrison.
    const size_t count=raid ? std::min<size_t>(12,available.size()/2) : std::min<size_t>(8,available.size());
    if (raid && count<3) return false;
    for (size_t i=0;i<count;++i)
        issue_order(available[i],false,get_order_type(Orders::AttackMove),{destination,nullptr});
    return count!=0;
}

void hard_campaign_tick217() {
    if (!hard_campaign_ai217 || !ai_campaign_session137() || campaign_control_lock || scenario_units_paused()
        || spectator || observer159 || outcome || unsigned(my_player)>=8 || ai_clock%96!=0) return;
    for (int owner=0;owner<8;++owner) {
        if (owner==my_player || st.players[owner].controller!=player_t::controller_computer_game
            || st.alliances[owner][my_player] || st.alliances[my_player][owner]) continue;
        // Every 2,112 simulation frames (about 89 seconds on Fastest).
        const bool raid=ai_clock>=2112 && (ai_clock/96)%22==owner*2;
        if (!raid && !base_defence_enabled) continue;
        a_vector<int> dispatched_towns;
        for (auto* depot:ai_depots(owner)) {
            const int town_index=ai_unit_town(owner,depot);
            if (raid && std::find(dispatched_towns.begin(),dispatched_towns.end(),town_index)!=dispatched_towns.end()) continue;
            if (hard_campaign_sortie217(owner,depot,raid) && raid) dispatched_towns.push_back(town_index);
        }
    }
}
