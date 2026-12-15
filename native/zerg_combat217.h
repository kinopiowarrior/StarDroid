// Included inside campaign_ai. These orders apply only to the improved skirmish opponents.
    bool zerg_combat217(int owner) const {
        return st.combat_ai217 && custom_melee_ai112() && st.players[owner].race == race_t::zerg;
    }

    void ai_zerg_army_requests217(int owner, a_vector<request>& req, int bases, bool late) {
        using U = UnitTypes;
        int air_supply = 0;
        for (int player = 0; player < 8; ++player) {
            if (player == owner || st.alliances[owner][player]) continue;
            for (auto* enemy : ptr(st.player_units[player])) {
                if (!enemy->sprite || !(enemy->sprite->visibility_flags & (1 << owner))
                    || unit_is_undetected(enemy,owner) || unit_dying(enemy) || !u_completed(enemy)
                    || us_hidden(enemy) || !u_flying(enemy) || ut_building(enemy) || ut_turret(enemy)
                    || unit_is_fighter(enemy) || u_invincible(enemy)) continue;
                // Count a carrier and its air wing once; empty transports and supply units
                // are not a reason to divert Greater Spire production into Devourers.
                if (!unit_or_subunit_air_weapon(enemy) && !unit_or_subunit_ground_weapon(enemy)
                    && !unit_is_carrier(enemy)) continue;
                air_supply += std::max(1, int(enemy->unit_type->supply_required.raw_value) / 2);
            }
        }
        if (!late && air_supply < 8) return;
        const int difficulty = melee_ai_level;
        const int devourers = std::min(4 + 3*difficulty, (air_supply+7)/8);
        const int guardians = 2 + difficulty + std::min(bases,3);
        if (late || ai_count(owner,int(U::Zerg_Hive),true) || ai_count(owner,int(U::Zerg_Greater_Spire),true))
            ai_request(req, int(U::Zerg_Devourer), std::max(1,devourers), air_supply>=8 ? 96 : 85);
        if (late) ai_request(req, int(U::Zerg_Guardian), air_supply>=16 ? 2 : guardians, 89);
        ai_request(req, int(U::Zerg_Scourge), std::min(6+4*difficulty, 4+air_supply/4), air_supply>=8 ? 91 : 82);
        // A late force needs ordinary ranged units as well as expensive air morphs.
        // Keep these below the priority of the tech requests that unlock the roster.
        ai_request(req, int(U::Zerg_Hydralisk), 4+2*difficulty+std::min(6,air_supply/8)+2*bases, 84);
        if (late) ai_request(req, int(U::Zerg_Zergling), 8+4*difficulty+2*std::min(bases,3), 69);
    }

    bool ai_zerg_can_reinforce217(int owner) {
        using U = UnitTypes;
        if (st.supply_used[owner][size_t(race_t::zerg)] >= max_supply95(owner,size_t(race_t::zerg))) return false;
        // Release the last fighters if their production was destroyed or there is no
        // income to replace them. Pending combat eggs can still join a depleted town.
        for (auto* u : ptr(st.player_units[owner])) {
            if (!unit_dying(u) && !u->build_queue.empty() && !ut_building(u->build_queue.front())
                && !ut_worker(u->build_queue.front()) && u->build_queue.front()->id!=U::Zerg_Overlord) return true;
        }
        if (!ai_count(owner,int(U::Zerg_Hatchery),true)) return false;
        if (st.current_minerals[owner] < 50 && !ai_count(owner,int(U::Zerg_Drone),true)) return false;
        return (game_st.unit_type_allowed[owner][U::Zerg_Zergling] && ai_count(owner,int(U::Zerg_Spawning_Pool),true))
            || (game_st.unit_type_allowed[owner][U::Zerg_Hydralisk] && ai_count(owner,int(U::Zerg_Hydralisk_Den),true))
            || (game_st.unit_type_allowed[owner][U::Zerg_Mutalisk] && ai_count(owner,int(U::Zerg_Spire),true));
    }

    void ai_zerg_group_guardian217(int owner, a_vector<std::pair<unit_t*,xy>>& wing, int staged_mutalisks) {
        using U = UnitTypes;
        const bool incoming = ai_count(owner,int(U::Zerg_Guardian)) > ai_count(owner,int(U::Zerg_Guardian),true);
        int available = ai_count(owner,int(U::Zerg_Mutalisk),false,true);
        if (!incoming && (!game_st.unit_type_allowed[owner][U::Zerg_Guardian]
            || !ai_count(owner,int(U::Zerg_Greater_Spire),true) || !available
            || !has_available_resources_for(owner,get_unit_type(U::Zerg_Guardian)))) return;
        // If this sweep would take every morph source, leave one home for the partner.
        bool keep_source = !incoming && available<=staged_mutalisks;
        wing.erase(std::remove_if(wing.begin(),wing.end(),[&](const auto& member){
            if (unit_is(member.first,U::Zerg_Guardian)) return true;
            if (keep_source && unit_is(member.first,U::Zerg_Mutalisk)) {keep_source=false;return true;}
            return false;
        }),wing.end());
    }

    bool ai_lurker_retreat217(unit_t* lurker, unit_t* enemy) {
        if (!u_burrowed(lurker) || !enemy || !lurker->ground_weapon_cooldown
            || !lurker->order_queue.empty() || units_distance(lurker,enemy)>80 || ut_building(enemy)
            || !unit_can_see_target(enemy,lurker) || !unit_can_attack_target(enemy,lurker)) return false;
        const auto* weapon = unit_target_weapon(enemy,lurker);
        if (!weapon || weapon_max_range(enemy,weapon)>=weapon_max_range(lurker,lurker->unit_type->ground_weapon)) return false;
        xy retreat;
        if (!ai_fallback_position217(lurker,enemy,lurker->unit_type,retreat)) return false;
        // Move is deliberately queued after unburrowing; the normal range check
        // redeploys after the fallback without overriding that move mid-animation.
        unburrow_unit(lurker);
        set_queued_order(lurker,false,get_order_type(Orders::Move),{retreat,nullptr});
        return true;
    }
