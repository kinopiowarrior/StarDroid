// Build with the native host test flags, wasm_backend.cpp and libsmacker.
// The ordinary scenario comes from tests/create_ums_buttons111.py.
#define main retained_ums_integration89_main
#include "native_ums_integration89.cpp"
#undef main

using U = UnitTypes;
using T = TechTypes;
using G = UpgradeTypes;
using I = ImageTypes;

struct Transfer {
    U unit;
    std::vector<T> techs;
    std::vector<G> upgrades;
};

// Brood War 1.16.1 ownership-transfer tables at 0x5011c8 and 0x5012e0.
// Every unit absent from these tables must leave the recipient's research alone.
static const Transfer retail[] = {
    {U::Terran_Marine, {T::Stim_Packs}, {G::U_238_Shells}},
    {U::Terran_Ghost, {T::Lockdown, T::Personnel_Cloaking}, {G::Ocular_Implants, G::Moebius_Reactor}},
    {U::Terran_Vulture, {T::Spider_Mines}, {G::Ion_Thrusters}},
    {U::Terran_Goliath, {}, {G::Charon_Boosters}},
    {U::Terran_Siege_Tank_Tank_Mode, {T::Tank_Siege_Mode}, {}},
    {U::Terran_Wraith, {T::Cloaking_Field}, {G::Apollo_Reactor}},
    {U::Terran_Science_Vessel, {T::Defensive_Matrix, T::Irradiate, T::EMP_Shockwave}, {G::Titan_Reactor}},
    {U::Terran_Battlecruiser, {T::Yamato_Gun}, {G::Colossus_Reactor}},
    {U::Terran_Siege_Tank_Siege_Mode, {T::Tank_Siege_Mode}, {}},
    {U::Terran_Firebat, {T::Stim_Packs}, {}},
    {U::Terran_Medic, {T::Healing, T::Restoration, T::Optical_Flare}, {G::Caduceus_Reactor}},
    {U::Zerg_Zergling, {T::Burrowing}, {G::Metabolic_Boost, G::Adrenal_Glands}},
    {U::Zerg_Hydralisk, {T::Burrowing, T::Lurker_Aspect}, {G::Muscular_Augments, G::Grooved_Spines}},
    {U::Zerg_Ultralisk, {}, {G::Anabolic_Synthesis, G::Chitinous_Plating}},
    {U::Zerg_Drone, {T::Burrowing}, {}},
    {U::Zerg_Overlord, {}, {G::Ventral_Sacs, G::Antennae, G::Pneumatized_Carapace}},
    {U::Zerg_Queen, {T::Infestation, T::Parasite, T::Spawn_Broodlings, T::Ensnare}, {G::Gamete_Meiosis}},
    {U::Zerg_Defiler, {T::Burrowing, T::Dark_Swarm, T::Plague, T::Consume}, {G::Metasynaptic_Node}},
    {U::Zerg_Infested_Terran, {T::Burrowing}, {}},
    {U::Protoss_Corsair, {T::Disruption_Web}, {G::Argus_Jewel}},
    {U::Protoss_Dark_Templar, {T::Dark_Archon_Meld}, {}},
    {U::Protoss_Dark_Archon, {T::Mind_Control, T::Feedback, T::Maelstrom}, {G::Argus_Talisman}},
    {U::Protoss_Zealot, {}, {G::Leg_Enhancements}},
    {U::Protoss_Dragoon, {}, {G::Singularity_Charge}},
    {U::Protoss_High_Templar, {T::Archon_Warp, T::Psionic_Storm, T::Hallucination}, {G::Khaydarin_Amulet}},
    {U::Protoss_Shuttle, {}, {G::Gravitic_Drive}},
    {U::Protoss_Scout, {}, {G::Apial_Sensors, G::Gravitic_Thrusters}},
    {U::Protoss_Arbiter, {T::Recall, T::Stasis_Field}, {G::Khaydarin_Core}},
    {U::Protoss_Carrier, {}, {G::Carrier_Capacity}},
    {U::Protoss_Reaver, {}, {G::Scarab_Damage, G::Reaver_Capacity}},
    {U::Protoss_Observer, {}, {G::Sensor_Array, G::Gravitic_Boosters}},
    {U::Zerg_Lurker, {T::Lurker_Aspect}, {}},
};

static void check(bool result, const std::string& message, U type) {
    if (!result) throw std::runtime_error(message + " (unit " + std::to_string(int(type)) + ")");
}

static unit_t* spawn(U type, xy pos, int owner) {
    auto& game = *g_campaign;
    auto* unit = game.create_completed_unit(game.get_unit_type(type), pos, owner);
    check(unit && unit->sprite, "Unable to create target", type);
    return unit;
}

static void transfer_tables() {
    auto& game = *g_campaign;
    for (int i = 0; i < int(U::None); ++i) {
        auto type = U(i);
        auto* unit = spawn(type, xy(400 + (i%24)*48, 400 + (i/24)*48), 1);
        for (int trial = 0; trial < 3; ++trial) {
            int donor = unit->owner;
            int recipient = 1 - donor;
            auto& techs = game.st.tech_researched;
            auto& upgrades = game.st.upgrade_levels;
            techs[donor].fill(trial == 1);
            // A map may store a noncanonical nonzero byte for "researched".
            techs[recipient].fill(trial == 2 ? 7 : 0);
            upgrades[donor].fill(trial == 0 ? 0 : 2);
            upgrades[recipient].fill(trial == 2 ? 3 : 0);
            auto expected_techs = techs[recipient];
            auto expected_upgrades = upgrades[recipient];
            for (const auto& row : retail) {
                if (row.unit != type) continue;
                for (T id : row.techs) expected_techs[id] |= techs[donor][id];
                for (G id : row.upgrades) expected_upgrades[id] = std::max(expected_upgrades[id], upgrades[donor][id]);
            }
            game.trigger_give_unit_to(unit, recipient);
            check(std::equal(expected_techs.begin(), expected_techs.end(), techs[recipient].begin()),
                  "Transferred the wrong technology", type);
            check(std::equal(expected_upgrades.begin(), expected_upgrades.end(), upgrades[recipient].begin()),
                  "Transferred the wrong upgrade level", type);
        }
    }
}

static void cast_from_card(unit_t* caster, T spell, unit_t* victim) {
    auto& game = *g_campaign;
    caster->energy = fp8::integer(200);
    game.current_selection_clear();
    game.current_selection_add(caster);
    game.menu = 0;
    game.refresh_card();
    auto it = std::find_if(game.card.begin(), game.card.end(), [&](const auto& action) {
        return action.act == play_ui::C_SPELL && action.tech == spell;
    });
    need89(it != game.card.end(), "Missing spell on command card");
    need89(game.run_command(0, int(it - game.card.begin())) && game.targeting, "Spell failed to enter targeting");
    game.issue_target(victim->position);
    game.targeting = false;
    for (int i = 0; i < 120 && caster->energy >= fp8::integer(195); ++i) native_step();
    need89(caster->energy < fp8::integer(195), "Spell command failed to execute");
}

static int images(const sprite_t* sprite, I first, I last) {
    int result = 0;
    if (sprite) for (const auto& image : sprite->images) {
        I id = image.image_type->id;
        if (id >= first && id <= last) ++result;
    }
    return result;
}

static int feedback_deaths(xy position, int elevation, int size) {
    int count = 0;
    for (auto* thing : ptr(g_campaign->st.active_thingies)) {
        const auto* sprite = thing->sprite;
        if (int(sprite->sprite_type->id) == int(SpriteTypes::SPRITEID_Feedback_Hit_Small) + size
            && sprite->position == position && sprite->elevation_level == elevation) ++count;
    }
    return count;
}

// Put an eligible unit in range and visible, then run the normal targeted spell order.
// Separate command-card casts below exercise selection, targeting, and simulation frames.
static void prepare_order(unit_t* caster, unit_t* target, Orders order) {
    auto& game = *g_campaign;
    target->sprite->visibility_flags |= 1 << caster->owner;
    target->detected_flags |= 1 << caster->owner;
    caster->energy = fp8::integer(200);
    caster->order_type = game.get_order_type(order);
    caster->order_target = {target->sprite->position, target};
    game.set_unit_heading(caster, game.xy_direction(target->sprite->position - caster->sprite->position));
}

static int feedback_targets() {
    auto& game = *g_campaign;
    auto* archon = find89(U::Protoss_Dark_Archon, 0);
    int count = 0;
    for (int i = 0; i < int(U::None); ++i) {
        auto* type = game.get_unit_type(U(i));
        if (game.ut_building(type) || !game.ut_has_energy(type)) continue;
        auto* target = spawn(U(i), xy(640,576), 1);
        if (game.u_invincible(target)) continue;
        ++count;
        const int size = game.unit_sprite_size(target);
        const auto hit = I(int(I::IMAGEID_Feedback_Small) + size);
        for (bool lethal : {false, true}) {
            target->energy = fp8::integer(25);
            target->hp = fp8::integer(lethal ? 1 : 100);
            target->shield_points = 0_fp8;
            const xy pos = target->sprite->position;
            const int elevation = target->sprite->elevation_level + 1;
            const int before = feedback_deaths(pos, elevation, size);
            prepare_order(archon, target, Orders::CastFeedback);
            game.order_Feedback(archon);
            check(target->energy == 0_fp8 && game.unit_dying(target) == lethal, "Feedback damage or energy", U(i));
            check(images(archon->sprite, I::IMAGEID_Feedback_Small, I::IMAGEID_Feedback_Hit_Large) == 0,
                  "Feedback attached to caster", U(i));
            if (lethal) check(feedback_deaths(pos, elevation, size) == before + 1, "Feedback death flash", U(i));
            else check(images((target->subunit ? target->subunit : target)->sprite, hit, hit) == 1,
                       "Feedback survivor overlay", U(i));
        }
    }
    return count;
}

static int matrix_targets() {
    auto& game = *g_campaign;
    auto* vessel = spawn(U::Terran_Science_Vessel, xy(512,512), 0);
    int count = 0;
    for (int i = 0; i < int(U::None); ++i) {
        auto* type = game.get_unit_type(U(i));
        if (game.ut_building(type) || game.ut_turret(type)) continue;
        auto* target = spawn(U(i), xy(640,576), 0);
        if (game.unit_is_fighter(target)) game.show_unit(target);
        if (game.u_invincible(target) || game.us_hidden(target)) continue;
        ++count;
        const auto* front = (target->subunit ? target->subunit : target)->sprite;
        const auto* back = target->sprite;
        const int size = game.unit_sprite_size(target);
        const auto front_id = I(int(I::IMAGEID_Defensive_Matrix_Front_Small) + size);
        const auto back_id = I(int(I::IMAGEID_Defensive_Matrix_Back_Small) + size);
        for (int k = 0; k < 2; ++k) {
            prepare_order(vessel, target, Orders::CastDefensiveMatrix);
            game.order_CastDefensiveMatrix(vessel);
            check(target->defensive_matrix_hp == fp8::integer(250) && target->defensive_matrix_timer == 168,
                  "Matrix did not refresh protection", U(i));
            check(images(front, front_id, front_id) == 1 && images(back, back_id, back_id) == 1,
                  "Missing or duplicated Matrix layers", U(i));
            game.deal_defensive_matrix_damage(target, fp8::integer(20));
            target->defensive_matrix_timer = 60;
        }
        // A save from a release that created duplicates may still have both pairs.
        game.create_defensive_matrix_image(target);
        game.deal_defensive_matrix_damage(target, target->defensive_matrix_hp);
        check(target->defensive_matrix_hp == 0_fp8 && target->defensive_matrix_timer == 0
              && images(front, front_id, front_id) == 0 && images(back, back_id, back_id) == 0,
              "Matrix remained visible after depletion", U(i));
        if (game.ut_can_burrow(type)) {
            game.set_unit_burrowed(target);
            prepare_order(vessel, target, Orders::CastDefensiveMatrix);
            game.order_CastDefensiveMatrix(vessel);
            check(target->defensive_matrix_hp == fp8::integer(250)
                  && images(front, front_id, front_id) == 0 && images(back, back_id, back_id) == 0,
                  "A burrowed unit lost protection or displayed Matrix layers", U(i));
        }
    }
    return count;
}

static void legacy_replay() {
    auto& game = *g_campaign;
    game_load_functions rules(game.st);
    rules.game_st.retail_parity221 = false;
    auto* marine = find89(U::Terran_Marine, 1);
    game.st.tech_researched[0][T::Stim_Packs] = false;
    game.st.tech_researched[1][T::Stim_Packs] = false;
    game.trigger_give_unit_to(marine, 0);
    need89(game.player_has_researched(0, T::Stim_Packs), "Old replay lost unconditional transfer");

    auto* caster = find89(U::Protoss_Dark_Archon, 0);
    auto* target = spawn(U::Protoss_High_Templar, xy(640,576), 1);
    target->energy = fp8::integer(20);
    prepare_order(caster, target, Orders::CastFeedback);
    game.order_Feedback(caster);
    need89(images(caster->sprite, I::IMAGEID_Feedback_Small, I::IMAGEID_Feedback_Hit_Large) == 1,
           "Old replay created Feedback on a different sprite");

    auto* vessel = spawn(U::Terran_Science_Vessel, xy(512,512), 0);
    for (int i = 0; i < 2; ++i) {
        prepare_order(vessel, marine, Orders::CastDefensiveMatrix);
        game.order_CastDefensiveMatrix(vessel);
    }
    need89(images(marine->sprite, I::IMAGEID_Defensive_Matrix_Front_Small, I::IMAGEID_Defensive_Matrix_Back_Large) == 4,
           "Old replay failed to allocate duplicate layers");
    game.deal_defensive_matrix_damage(marine, marine->defensive_matrix_hp);
    need89(images(marine->sprite, I::IMAGEID_Defensive_Matrix_Front_Small, I::IMAGEID_Defensive_Matrix_Back_Large) == 2,
           "Old replay removed a different number of layers");
}

int main(int argc, char** argv) {
    try {
        need89(argc == 3, "Usage: native_spell_parity221 CORE_MPQS ums111-stockcards-ordinary.scx");
        core89(argv[1]);
        open_archive(3, argv[2]);
        int races[8] = {2,1}, players[8] = {1,2};
        configured_init(640,480,0,races,players,2,true,false,false,nullptr,false,false,true,nullptr,nullptr,0,2,24,0);
        for (int i = 0; i < 12; ++i) native_step();
        auto baseline = save_game();
        transfer_tables();
        restore_game(baseline);
        int feedback = feedback_targets();
        restore_game(baseline);
        int matrix = matrix_targets();
        restore_game(baseline);
        auto& game = *g_campaign;
        auto* marine = find89(U::Terran_Marine, 1);
        auto* archon = find89(U::Protoss_Dark_Archon, 0);
        game.st.tech_researched[0][T::Stim_Packs] = false;
        game.st.tech_researched[1][T::Stim_Packs] = false;
        cast_from_card(archon, T::Mind_Control, marine);
        need89(marine->owner == 0 && !game.unit_can_use_tech(marine, game.get_tech_type(T::Stim_Packs)),
               "Mind Control command unlocked unresearched Stim");

        auto* templar = spawn(U::Protoss_High_Templar, xy(640,576), 1);
        templar->energy = fp8::integer(20);
        cast_from_card(archon, T::Feedback, templar);
        need89(images(templar->sprite, I::IMAGEID_Feedback_Small, I::IMAGEID_Feedback_Hit_Large) == 1,
               "Feedback command missed target sprite");

        auto* probe = find89(U::Protoss_Probe, 0);
        auto* vessel = spawn(U::Terran_Science_Vessel, probe->position + xy(36,-78), 0);
        cast_from_card(vessel, T::Defensive_Matrix, probe);
        cast_from_card(vessel, T::Defensive_Matrix, probe);
        probe->defensive_matrix_timer = 1;
        for (int i = 0; i < 16; ++i) native_step();
        need89(probe->defensive_matrix_hp == 0_fp8
               && !images(probe->sprite, I::IMAGEID_Defensive_Matrix_Front_Small, I::IMAGEID_Defensive_Matrix_Back_Large),
               "Recast Matrix remained after timer expiry");
        restore_game(baseline);
        legacy_replay();
        std::cout << "PASS 228 ownership-transfer types, " << feedback << " Feedback target types "
                  << "in both outcomes, " << matrix << " Matrix target types, and three live command cards\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
