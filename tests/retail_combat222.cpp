// Verify stock combat data, normal acquisition, missile iscript and battery orders.
#include "../native/runtime.cpp"
#include <iostream>

using namespace bwgame;
using U = UnitTypes;
using I = ImageTypes;
using W = WeaponTypes;

static void require(bool ok, const char* reason) {
    if (!ok) throw std::runtime_error(reason);
}

static void start(bool expansion, bool current = true) {
    int races[8] = {1, 0}, players[8] = {1, 2};
    configured_init(640, 480, 0, races, players, 2, expansion, true, false);
    g_ui->st.game->retail_parity222 = current;
    g_ui->st.alliances[0][1] = g_ui->st.alliances[1][0] = 0;
    g_ui->st.upgrade_levels[0].fill(0);
    g_ui->st.upgrade_levels[1].fill(0);
    require(bool(g_ui->eud198_expansion()) == expansion, "Game ruleset lost at startup");
}

static unit_t* create(U type, int owner, xy pos) {
    auto* u = g_ui->create_completed_unit(g_ui->get_unit_type(type), pos, owner);
    require(u != nullptr, "Could not spawn fixture");
    u->sprite->visibility_flags = 255;
    g_ui->u_unset_status_flag(u, unit_t::status_flag_disabled);
    return u;
}

static void acquisition(bool current) {
    start(true, current);
    auto* scourge = create(U::Zerg_Scourge, 1, {950,960});
    auto* near = create(U::Terran_Wraith, 0, {1010,960});
    auto* far = create(U::Terran_Wraith, 0, {1060,960});
    near->hp = fp8::integer(10);
    far->hp = fp8::integer(120);
    require(g_ui->find_acquire_target(scourge) == (current ? far : near), "AI Scourge target");
    g_ui->st.players[1].controller = player_t::controller_occupied;
    require(g_ui->find_acquire_target(scourge) == near, "Player Scourge target");
    g_ui->st.players[1].controller = player_t::controller_computer_game;
    auto* marine = create(U::Terran_Marine, 1, {950,1320});
    auto* enemy = create(U::Terran_Marine, 0, {1165,1320});
    require(g_ui->find_acquire_target(marine) == (current ? enemy : nullptr), "AI sight-range acquisition");
    require(!g_ui->unit_target_in_weapon_movement_range(marine,enemy), "Acquisition extended rifle range");
    require(g_ui->find_acquire_random_target(marine) == nullptr, "Random search extended to sight range");
    g_ui->st.players[1].controller = player_t::controller_occupied;
    require(g_ui->find_acquire_target(marine) == nullptr, "Human search extended to sight range");
}

static void hero_stats(bool expansion, bool current) {
    start(expansion, current);
    auto* ling = create(U::Zerg_Zergling, 0, {890,900});
    auto* devil = create(U::Hero_Devouring_One, 0, {920,900});
    auto* ultra = create(U::Zerg_Ultralisk, 0, {1000,900});
    auto* torrasque = create(U::Hero_Torrasque, 0, {1100,900});
    require(!g_ui->u_speed_upgrade(ling) && g_ui->u_speed_upgrade(devil) == current &&
            g_ui->u_cooldown_upgrade(devil), "Zergling hero upgrades");
    require((devil->flingy_top_speed > ling->flingy_top_speed) == current, "Zergling hero movement speed");
    const bool innate = current && expansion;
    require(!g_ui->u_speed_upgrade(ultra) && g_ui->u_speed_upgrade(torrasque) == innate &&
            (torrasque->flingy_top_speed > ultra->flingy_top_speed) == innate, "Ultralisk hero movement speed");
    require(g_ui->unit_armor(torrasque).integer_part() == (innate ? 6 : 4), "Torrasque innate plating");
    g_ui->st.upgrade_levels[0][UpgradeTypes::Chitinous_Plating] = 1;
    g_ui->st.upgrade_levels[0][UpgradeTypes::Zerg_Carapace] = 1;
    const bool plating = expansion || !current;
    require(g_ui->unit_armor(ultra).integer_part() == ultra->unit_type->armor + 1 + 2 * plating &&
            g_ui->unit_armor(torrasque).integer_part() == torrasque->unit_type->armor + 1 + 2 * plating,
            "Chitinous Plating applied twice or in the wrong ruleset");
    auto* fenix = create(U::Hero_Fenix_Dragoon, 0, {1000,1120});
    auto* schezar = create(U::Hero_Alan_Schezar, 0, {1160,1120});
    bool boosted = expansion || !current;
    require(g_ui->weapon_max_range(fenix, fenix->unit_type->ground_weapon) == (boosted ? 192 : 128)
            && g_ui->unit_target_acquisition_range(fenix) == fenix->unit_type->target_acquisition_range + 2 * boosted,
            "Fenix range");
    for (unit_t* part : {schezar, schezar->subunit}) {
        auto* weapon = g_ui->get_weapon_type(W::Hellfire_Missile_Pack_Alan_Schezar);
        require(part && g_ui->weapon_max_range(part,weapon) == (boosted ? 256 : 160) &&
                g_ui->unit_target_acquisition_range(part) == part->unit_type->target_acquisition_range + 3 * boosted,
                "Schezar AA range");
        require(g_ui->weapon_max_range(part,g_ui->get_weapon_type(W::Twin_Autocannons_Alan_Schezar)) ==
                g_ui->get_weapon_type(W::Twin_Autocannons_Alan_Schezar)->max_range, "Schezar ground range");
    }
}

static void trail(bool expansion, bool hero, bool upgrade, bool current) {
    start(expansion, current);
    auto* shooter = create(hero ? U::Hero_Alan_Schezar : U::Terran_Goliath, 0, {980,980});
    auto* target = create(U::Terran_Battlecruiser, 1, {1260,980});
    g_ui->st.upgrade_levels[0][UpgradeTypes::Charon_Boosters] = upgrade;
    shooter->order_target = {target->sprite->position,target};
    auto* w = g_ui->get_weapon_type(hero ? W::Hellfire_Missile_Pack_Alan_Schezar : W::Hellfire_Missile_Pack);
    require(g_ui->create_bullet(w, shooter, shooter->sprite->position, 0, shooter->heading), "Missing missile");
    bool enhanced = false, saw_trail = false;
    for (int i = 0; i < 25; ++i) {
        g_ui->update_bullets();
        for (const auto& t : g_ui->st.active_thingies) {
            auto id = t.sprite->sprite_type->id;
            if (id == SpriteTypes::SPRITEID_Halo_Rockets_Trail) enhanced = saw_trail = true;
            if (id == SpriteTypes::SPRITEID_Longbolt_Gemini_Missiles_Trail) saw_trail = true;
        }
    }
    require(saw_trail && enhanced == (upgrade || (current && hero && expansion)), "Wrong Goliath missile trail");
}

static void battery(bool current, U target_type) {
    start(true, current);
    auto* charger = create(U::Protoss_Shield_Battery,0,{1250,1000});
    auto* target = create(target_type,0,{1180,1000});
    charger->energy = fp8::integer(150);
    target->shield_points = fp8::integer(12);
    g_ui->ensnare_unit(target);
    g_ui->set_unit_order(target,g_ui->get_order_type(Orders::RechargeShieldsUnit),charger);
    for(int n = 0; n < 5 && target->order_state != 3; ++n) g_ui->order_RechargeShieldsUnit(target);
    const int size = g_ui->unit_sprite_size(target);
    int front = -1, glow = -1, body = -1, index = 0;
    for (const auto& image : target->sprite->images) {
        if (int(image.image_type->id) == int(I::IMAGEID_Ensnare_Overlay_Small) + size) front = index;
        if (int(image.image_type->id) == int(I::IMAGEID_Recharge_Shields_Small) + size) glow = index;
        if (&image == target->sprite->main_image) body = index;
        ++index;
    }
    require(front >= 0 && glow >= 0 && body > glow && (front < glow) == current, "Battery overlay order");
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Usage: retail_combat222 CORE_MPQS MELEE_MAP");
        std::string root = argv[1];
        open_archive(0,root + "/StarDat.mpq");
        open_archive(1,root + "/BrooDat.mpq");
        open_archive(2,root + "/patch_rt.mpq");
        open_archive(3,argv[2]);
        for (bool current : {false,true}) {
            acquisition(current);
            for (bool expansion : {false,true}) hero_stats(expansion,current);
            for (U unit : {U::Protoss_Zealot,U::Protoss_Dragoon,U::Protoss_Scout}) battery(current,unit);
        }
        for (bool expansion : {false,true}) for (bool hero : {false,true}) for (bool upgrade : {false,true})
            trail(expansion,hero,upgrade,true);
        trail(true,true,false,false);
        std::cout << "PASS: retail combat, hero attributes, missile trails, battery layers and legacy rules\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
