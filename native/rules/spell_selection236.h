// Included in campaign_ai. Only automatic spell decisions enter this path.
// Keep the command eligibility and payment checks in the regular order system.
// PC 0x4A1290 reserves the chosen unit across all computer players until
// the next unit update. A reservation never belongs to a position or caster.
// These decisions all run in the same simulation frame in StarDroid.
struct spell_claim238 { unit_id id; unsigned mask; };
a_vector<spell_claim238> spell_claims238;
int spell_claim_frame238=-1;

bool stock_spells238() const {
    return game_st.retail_parity238 && !game_st.eud_enabled95;
}

bool stock_spells239() const {
    return game_st.retail_parity239 && stock_spells238();
}

bool spell_enemy236(unit_t* caster, unit_t* u, bool protected_search=false) {
    using U = UnitTypes;
    // Stock enemy spell searches allow visible Hallucinations. This option
    // stays local to the spell selector, away from mines, cloak and Stim.
    if (u_loaded(u)) return false;
    if (stock_spell_rules240()) {
        // PC 0x440E30 tests visibility, detection and allegiance. A
        // pending death is still indexed until its first Die update.
        if (ut_turret(u) || us_hidden(u) || (unit_dying(u) && u->order_state != 0) ||
            (!protected_search && (u_invincible(u) || u->stasis_timer)) ||
            !unit_target_is_enemy(caster,u) || !unit_can_see_target(caster,u)) return false;
    } else if (!ai_spell_enemy(caster,u,game_st.retail_parity237)) return false;
    if (unit_is(u,U::Terran_Vulture_Spider_Mine) || unit_is(u,U::Protoss_Interceptor) ||
        unit_is(u,U::Protoss_Scarab)) return false;
    const int order = int(u->order_type->id);
    return order<81 || order>83; // workers entering, waiting for or harvesting gas
}

bool threatens_ally236(unit_t* caster, unit_t* u, bool air_only=false) {
    unit_t* victim=u->order_target.unit;
    return victim && victim->owner<8 && st.alliances[caster->owner][victim->owner] &&
        (!air_only || u_flying(victim));
}

bool conversion_target236(unit_t* u) {
    using U=UnitTypes;
    if (ut_hero(u) || ut_building(u)) return false;
    switch(u->unit_type->id) {
    case U::Terran_Dropship: case U::Protoss_Shuttle:
        if (unit_first_loaded_unit(u)) return true;
        break;
    case U::Terran_Siege_Tank_Tank_Mode: case U::Terran_Siege_Tank_Siege_Mode:
    case U::Terran_Science_Vessel: case U::Terran_Battlecruiser: case U::Terran_Medic:
    case U::Zerg_Ultralisk: case U::Zerg_Overlord: case U::Zerg_Queen: case U::Zerg_Defiler:
    case U::Zerg_Devourer: case U::Zerg_Lurker: case U::Protoss_Dark_Archon:
    case U::Protoss_High_Templar: case U::Protoss_Arbiter: case U::Protoss_Carrier:
    case U::Protoss_Reaver: return true;
    default: break;
    }
    const auto* threshold=get_unit_type(U::Protoss_Dark_Templar);
    return u->unit_type->mineral_cost>=threshold->mineral_cost && u->unit_type->gas_cost>=threshold->gas_cost;
}

bool spell_unit_wanted236(unit_t* c,unit_t* u,Orders spell) {
    using U=UnitTypes;
    const int life=visible_hp_plus_shields(u);
    switch(spell) {
    case Orders::FireYamatoGun:
        if (u_grounded_building(u) && unit_can_attack(u)) return true;
        if (unit_is(u,U::Terran_Bunker) && unit_first_loaded_unit(u)) return true;
        return !ut_hero(u) && !unit_is(u,U::Zerg_Egg) && life>=200 && life<=450;
    case Orders::CastLockdown:
        return !unit_is_disabled(u) && ut_mechanical(u) && !ut_building(u) &&
            (unit_is(u,U::Protoss_Carrier) || unit_is(u,U::Protoss_Reaver) ||
             ((unit_is(u,U::Terran_Dropship) || unit_is(u,U::Protoss_Shuttle)) &&
              u_movement_flag(u,2) && unit_first_loaded_unit(u)) || threatens_ally236(c,u));
    case Orders::CastFeedback:
        return !ut_hero(u) && !ut_building(u) && ut_has_energy(u) && u->energy.integer_part()>=life;
    case Orders::CastMindControl: return conversion_target236(u);
    case Orders::CastOpticalFlare:
        return !ut_building(u) && !u->blinded_by && (unit_can_detect(u) || life>80);
    case Orders::CastParasite:
        // The search and the later casting check intentionally differ. The
        // latter still rejects a mark from any player (PC 0x492140).
        if (stock_spells238() && ai_campaign_flag223(c->owner)) return !u->parasite_flags;
        if (stock_spells238() ? (u->parasite_flags & (1u<<c->owner)) : u->parasite_flags) return false;
        return unit_can_detect(u) || unit_provides_space(u) ||
            (ut_has_energy(u) && !u_hallucination(u)) || ut_worker(u) || life>=300;
    case Orders::CastSpawnBroodlings:
        return !ut_hero(u) && (life>=100 || ut_worker(u) || unit_is_tank(u) ||
            unit_is(u,U::Terran_Siege_Tank_Siege_Mode) || unit_is(u,U::Terran_Medic) ||
            (int(u->order_type->id)>=123 && int(u->order_type->id)<=129));
    case Orders::CastIrradiate:
        return !u->irradiate_timer && ut_organic(u) && !ut_building(u) &&
            !unit_is(u,U::Zerg_Larva) && !unit_is(u,U::Zerg_Egg) && !unit_is(u,U::Zerg_Lurker_Egg);
    case Orders::CastRestoration:
        return life>60 && (u->lockdown_timer || u->irradiate_timer || u->ensnare_timer ||
            u->plague_timer || u->maelstrom_timer ||
            (stock_spells238() ? u->acid_spore_count : u->blinded_by));
    case Orders::CastDefensiveMatrix:
        return !u->defensive_matrix_hp.raw_value && u->order_target.unit && !u_requires_detector(u) &&
            max_visible_hp(u)>=100 && u->hp.ceil().integer_part()<=75;
    case Orders::CastHallucination:
        return unit_is(u,U::Protoss_Carrier) || unit_is(u,U::Protoss_Arbiter) ||
            unit_is(u,U::Protoss_Archon) || unit_is(u,U::Protoss_Scout);
    default:return false;
    }
}

// Two independent EMP searches. Pool shields first, then the energy of real
// casters. For other areas count exposed enemy durability against allied risk.
bool area_worth_casting236(unit_t* c,unit_t* center,Orders spell,bool energy_pass) {
    const bool emp=spell==Orders::CastEMPShockwave;
    const bool plague=spell==Orders::CastPlague;
    const bool maelstrom=spell==Orders::CastMaelstrom;
    const bool storm=spell==Orders::CastPsionicStorm;
    if (emp && !(energy_pass ? ut_has_energy(center) : center->unit_type->has_shield)) return false;
    if (storm && center->storm_timer) return false;
    if (plague && (ut_hero(center) || center->plague_timer)) return false;
    if (spell==Orders::CastStasisField && (ut_building(center) || !threatens_ally236(c,center))) return false;
    if (spell==Orders::CastEnsnare && (!u_can_move(center) || center->ensnare_timer || !threatens_ally236(c,center))) return false;
    if (maelstrom && (!ut_organic(center) || ut_building(center) || center->maelstrom_timer ||
            unit_is_egg(center) || unit_is(center,UnitTypes::Zerg_Larva))) return false;
    if (maelstrom && unit_is(center,UnitTypes::Zerg_Overlord) && u_movement_flag(center,2) &&
            unit_first_loaded_unit(center)) return true;
    if (maelstrom && !threatens_ally236(c,center)) return false;
    if (spell==Orders::CastDisruptionWeb) {
        auto* attacker=unit_is(center,UnitTypes::Terran_Bunker)?unit_first_loaded_unit(center):center;
        if (!attacker || u_cannot_attack(center) || !threatens_ally236(c,attacker,true)) return false;
        return (!u_flying(center) && units_distance(c,center)<=256) ||
            unit_is(center,UnitTypes::Terran_Bunker) || unit_is(center,UnitTypes::Terran_Missile_Turret) ||
            unit_is(center,UnitTypes::Protoss_Photon_Cannon) || unit_is(center,UnitTypes::Zerg_Spore_Colony);
    }
    const auto w=order_weapon168(get_order_type(spell));
    if (w==WeaponTypes::None) return false;
    const auto* weapon=get_weapon_type(w);
    int hostile=0, friendly=0;
    // 004E82E0 passes the original bounds to the unit index. A footprint
    // covering the entire X interval can have both edges outside it.
    const auto area=square_at(center->position,emp?160:96);
    for (auto* n:(stock_rules241()?find_indexed_area230(area):find_units(area))) {
        // The unit finder retains Die state 0 through this update. PC
        // includes its remaining shields, energy or life in the same scan.
        if (ut_turret(n) || (unit_dying(n) && (!stock_spell_rules240() || n->order_state!=0)) ||
            us_hidden(n) || u_loaded(n) || u_invincible(n) || n->stasis_timer) continue;
        if (!weapon_can_target_unit(weapon,n,c)) continue;
        if (unit_target_is_enemy(c,n)) {
            // PC 0x440E30 checks the center. Its area evaluators count
            // nearby enemies even in fog or without detection. The earlier
            // exclusions for loaded, hidden or invulnerable objects still apply.
            if (!stock_spells239() && !unit_can_see_target(c,n)) continue;
            if (emp) {
                if (energy_pass) {
                    if (ut_has_energy(n) && !u_hallucination(n)) hostile+=n->energy.integer_part();
                } else if (n->unit_type->has_shield) hostile+=n->shield_points.integer_part();
            } else if (!maelstrom || (ut_organic(n) && !n->maelstrom_timer)) {
                hostile+=plague ? n->hp.ceil().integer_part() : visible_hp_plus_shields(n);
            }
        } else if (!emp && st.alliances[c->owner][n->owner]) friendly+=visible_hp_plus_shields(n);
    }
    if (emp) return hostile>=200;
    const bool ambush=storm && ai_hard_tactics() && u_burrowed(center) && unit_is(center,UnitTypes::Zerg_Lurker);
    return (hostile>=250 || ambush) && hostile>friendly*2;
}

unit_t* swarm_anchor236(unit_t* c, unit_t* attacker) {
    using W=weapon_type_t;
    if (!threatens_ally236(c,attacker)) return nullptr;
    auto* defender=attacker->order_target.unit;
    if (u_flying(defender) || defender->subunit || unit_is_under_dark_swarm(defender)) return nullptr;
    auto* melee=unit_or_subunit_ground_weapon(defender);
    if (!melee || melee->bullet_type!=W::bullet_type_appear_at_source_unit) return nullptr;
    auto* shot=unit_or_subunit_ground_weapon(attacker);
    if (!shot || (shot->bullet_type!=W::bullet_type_fly && shot->bullet_type!=W::bullet_type_follow_target &&
        shot->bullet_type!=W::bullet_type_appear_at_target_unit && shot->bullet_type!=W::bullet_type_bounce)) return nullptr;
    return u_flying(attacker)?defender:attacker;
}

bool try_spell236(unit_t* c,Orders spell,int radius,bool energy_pass=false,bool extra_restoration=false) {
    if (!ai_spell_ready(c,spell)) return false;
    const bool support=spell==Orders::CastRestoration || spell==Orders::CastDefensiveMatrix || spell==Orders::CastHallucination;
    const bool area=spell==Orders::CastPlague || spell==Orders::CastStasisField || spell==Orders::CastEMPShockwave ||
        spell==Orders::CastEnsnare || spell==Orders::CastDisruptionWeb || spell==Orders::CastMaelstrom ||
        spell==Orders::CastPsionicStorm || spell==Orders::CastDarkSwarm;
    auto* order=get_order_type(spell);
    const auto wid=order_weapon168(order);
    const bool by_weapon=order_uses_weapon_targeting101(order) && wid!=WeaponTypes::None;
    const bool modern = stock_spell_rules240();
    // These four PC search callbacks can pick a protected unit. Keep
    // the actual cast validation independent, including manual orders.
    const bool protected_search = modern && (spell==Orders::FireYamatoGun ||
        spell==Orders::CastOpticalFlare || spell==Orders::CastFeedback || spell==Orders::CastMindControl);
    const auto search=extra_restoration ? map_bounds() : square_at(c->position,radius);
    const bool pool_emp = game_st.retail_parity237 && spell==Orders::CastEMPShockwave;
    const bool parasite_search=stock_spells238() && spell==Orders::CastParasite;
    auto eligible = [&](unit_t* u) -> bool {
        // The PC nearest-unit search excludes the origin, including the
        // designated Medic's map-wide search. Manual orders are independent.
        if (stock_rules241() && u==c) return false;
        if (support) {
            if ((unit_dying(u) && (!modern || u->order_state!=0)) || ut_building(u) || ut_turret(u) ||
                u_invincible(u) || us_hidden(u) || u_loaded(u) || (!modern && u_hallucination(u)) ||
                u->stasis_timer) return false;
            if (game_st.retail_parity237 && spell==Orders::CastDefensiveMatrix) {
                if (unit_target_is_enemy(c,u)) return false;
            } else if (u->owner!=c->owner) return false;
        } else if (!spell_enemy236(c,u,protected_search)) return false;
        if (!pool_emp && !parasite_search && !computer_spell_needed227(spell,u)) return false;
        if (by_weapon && !(protected_search && u_invincible(u)) &&
            !weapon_can_target_unit(get_weapon_type(wid),u,c)) return false;
        if (!area && !by_weapon && !unit_tech_target_valid(c,get_tech_type(order_tech168(order)),u,protected_search)) return false;
        if (spell==Orders::CastDarkSwarm) {
            u=swarm_anchor236(c,u);
            if (!u) return false;
        } else if (area) {
            if (!area_worth_casting236(c,u,spell,energy_pass)) return false;
        } else if (extra_restoration) {
            if (!u->parasite_flags && !u->maelstrom_timer) return false;
        } else if (!spell_unit_wanted236(c,u,spell)) return false;
        return stock_spells238() || !ai_spell_reserved(c,spell,area?nullptr:u,u->position);
    };
    unit_t* chosen=nullptr;
    if (modern) {
        // PC 0x4E8740 walks the four edges outward from the caster.
        // The center must be in the half-open bounds. The first unit
        // at the best game distance wins regardless of creation order.
        chosen=find_nearest_unit(c,search,eligible);
    } else {
        int best=0;
        for (auto* u:find_units(search)) {
            int distance=xy_length(c->position-u->position);
            if ((!chosen || distance<best) && eligible(u)) {
                chosen=u;
                best=distance;
            }
        }
    }
    if (chosen && spell==Orders::CastDarkSwarm) chosen=swarm_anchor236(c,chosen);
    if (!chosen) return false;
    // Check after choosing the best target. A contested first choice does
    // not redirect the same spell to the next target. Parasite uses bit 2.
    const unsigned claim=spell==Orders::CastParasite ? 4u : 1u;
    const auto id=get_unit_id(chosen);
    if (stock_spells238()) {
        if (spell_claim_frame238!=st.current_frame) {
            spell_claim_frame238=st.current_frame;
            spell_claims238.clear();
        }
        for (const auto& pending:spell_claims238) {
            if (pending.id==id && (pending.mask & claim)) return false;
        }
    }
    // PC AI submits the selected unit even for splash spells. Keep its
    // coordinates as the fallback if an order loses the unit on the way.
    action_functions af(st,ai_actions);
    af.action_select(c->owner,c);
    if (!af.action_order(c->owner,order,chosen->position,chosen,nullptr,false)) return false;
    if (stock_spells238()) spell_claims238.push_back({id,claim});
    return true;
}

bool choose_spell236(unit_t* u) {
    using O=Orders;
    using U=UnitTypes;
    const bool full=u->energy>=unit_max_energy(u);
    const int normal=ai_campaign_flag223(u->owner)?2048:1024;
    auto cast=[&](O order,int radius) {return try_spell236(u,order,radius);};
    switch(u->unit_type->id) {
    case U::Terran_Ghost:return cast(O::CastLockdown,normal);
    case U::Terran_Battlecruiser:return cast(O::FireYamatoGun,int(std::max(game_st.map_tile_width,game_st.map_tile_height))*32);
    case U::Terran_Medic:
        if (cast(O::CastRestoration,1024)) return true;
        // PC 0x4A19F4: secondary map-wide search in the ordinary AI
        // dispatcher, after the local search and before Optical Flare.
        if (stock_spells239() && u->order_type->id!=O::CastRestoration &&
            restoration_medic239(u->owner)==u && try_spell236(u,O::CastRestoration,0,false,true)) return true;
        return full && cast(O::CastOpticalFlare,1024);
    case U::Terran_Science_Vessel:
        return cast(O::CastEMPShockwave,2048) || try_spell236(u,O::CastEMPShockwave,2048,true) ||
            cast(O::CastDefensiveMatrix,2048) || cast(O::CastIrradiate,2048);
    case U::Zerg_Defiler:
        return cast(O::CastPlague,4096) || cast(O::CastDarkSwarm,normal) || ai_support_spell(u,true);
    case U::Zerg_Queen:
        if (stock_spells238()) {
            // PC 0x4A14EF uses stream 42 once per campaign decision. Its
            // low byte selects Parasite independently of full energy.
            const bool mission=ai_campaign_flag223(u->owner);
            if (mission) {
                if ((lcg_rand(42)&255)==1) return cast(O::CastParasite,2048);
            } else if (full && ai_spell_ready(u,O::CastParasite)) {
                return cast(O::CastParasite,2048);
            }
            return cast(O::CastSpawnBroodlings,2048) || ((mission || full) && cast(O::CastEnsnare,normal));
        }
        if (full && ai_spell_ready(u,O::CastParasite)) return cast(O::CastParasite,2048);
        return cast(O::CastSpawnBroodlings,2048) || cast(O::CastEnsnare,normal);
    case U::Protoss_High_Templar:
        return cast(O::CastPsionicStorm,normal) || (full && cast(O::CastHallucination,1024));
    case U::Protoss_Arbiter:return cast(O::CastStasisField,normal);
    case U::Protoss_Corsair:return cast(O::CastDisruptionWeb,normal*2);
    case U::Protoss_Dark_Archon:
        return cast(O::CastFeedback,normal) || cast(O::CastMindControl,1024) ||
            (full && cast(O::CastMaelstrom,normal));
    // The stock automatic dispatcher has ten caster entries. Heroes keep
    // their explicitly issued orders, without inheriting the AI of a lookalike.
    default:return false;
    }
}
