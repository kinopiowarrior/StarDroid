// Supply and selected-unit information on both sides of the live/replay visibility boundary.
#define main resource11_regression
#include "native_resource_hud11.cpp"
#undef main
using U = UnitTypes;

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Supply the original core MPQ directory");
        check(resource11_regression(argc, argv) == 0, "Original resource regression failed");
        std::string root = argv[1];
        open_archive(0, root + "/STARDAT.MPQ");
        open_archive(1, root + "/BROODAT.MPQ");
        open_archive(2, root + "/patch_rt.mpq");
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int races[8]{0,1}, slots[8]{1,2};
        configured_init(640, 480, 0, races, slots, 0, true, false, false);
        auto& ui = *g_ui;
        ui.fog_player = -1;
        auto details = [&](unit_t* unit) -> std::string { select(unit); return ui.unit_details(); };
        auto has = [](const std::string& text, const char* row) { return text.find(row) != text.npos; };

        for (U type : {U::Terran_Supply_Depot, U::Protoss_Pylon, U::Zerg_Overlord}) {
            auto* enemy = fixture(type, 1);
            auto* own = fixture(type, 0);
            auto hidden = fields(details(enemy));
            check(hidden[7] == "0" && hidden[8] == "0" && hidden[9] == "0" && hidden[11] == "0", "Foreign supply leaked");
            check(std::stoi(fields(details(own))[7]) > 0, "Own supply missing");
            if (type == U::Zerg_Overlord) {
                auto* passenger = fixture(U::Zerg_Hydralisk, 1);
                ui.st.upgrade_levels[1][UpgradeTypes::Ventral_Sacs] = 1;
                enemy->loaded_units[0] = ui.get_unit_id(passenger);
                check(fields(details(enemy)) == hidden && std::string(ui.cargo_status()).empty(), "Foreign Overlord occupancy leaked");
                ui.playback100.active = ui.spectator = true;
                check(fields(details(enemy))[11]=="1" && !std::string(ui.cargo_status()).empty(), "Replay passenger unavailable");
                ui.playback100.active = ui.spectator = false;
            }
        }

        auto* overlord = fixture(U::Zerg_Overlord, 0);
        ui.st.game->eud_enabled95 = true;
        ui.st.eud_supply_max95[0][0] = fp1::integer(80);
        ui.st.supply_used[0][0] = fp1::from_raw(9);
        ui.st.supply_available[0][0] = fp1::integer(100);
        auto panel = fields(details(overlord));
        check(panel[8] == "5" && panel[9] == "80" && panel[12] == "80", "Half supply or authored cap in panel");
        fixture(U::Terran_Marine, 0);
        ui.st.supply_available[0][1] = ui.st.supply_available[0][2] = fp1::zero();
        auto top = fields(ui.resources());
        check(top[4] == "1" && top[5] == "5" && top[6] == "80", "Foreign troop added zero-capacity row or top supply wrong");
        ui.st.supply_available[0][1] = fp1::from_raw(15);
        top = fields(ui.resources());
        check(top[4] == "3" && top[8] == "8", "Capacity did not enable race or round up");
        ui.st.game->eud_enabled95 = false;

        for (U type : {U::Terran_Refinery, U::Protoss_Assimilator, U::Zerg_Extractor}) {
            for (int owner : {0,1}) {
                auto* gas = fixture(type, owner);
                gas->building.resource.resource_count = 988;
                check((select(gas)[2] == "Gas 988") == (owner == 0), "Gas visibility changed for wrong viewer");
                gas->building.resource.resource_count = 0;
                check((select(gas)[2] == "Gas 0") == (owner == 0), "Depletion leaked or disappeared");
            }
        }
        for (U type : {U::Protoss_High_Templar, U::Terran_Science_Vessel, U::Terran_Marine, U::Zerg_Scourge, U::Zerg_Infested_Terran}) {
            auto* unit = fixture(type, 0);
            unit->kill_count = 1;
            check((fields(details(unit))[13] == "1") == (type != U::Zerg_Scourge && type != U::Zerg_Infested_Terran), "Kills eligibility");
            unit->kill_count = 0;
            check((fields(details(unit))[13] == "1") == (type == U::Terran_Marine), "Zero-kill eligibility");
        }
        for (U type : {U::Terran_Marine, U::Protoss_Zealot}) {
            for (int owner : {0,1}) {
                auto* unit = fixture(type, owner);
                ui.u_set_status_flag(unit, unit_t::status_flag_hallucination);
                auto text = details(unit);
                check(has(text, "\nweapon\t") == (owner == 1) && has(text, "\narmor\t") == (owner == 1), "Hallucination equipment leaked");
                check((fields(text)[13] == "1") == (owner == 1), "Hallucination kills leaked");
                ui.playback100.active = ui.spectator = true;
                text = details(unit);
                check(!has(text, "\nweapon\t") && fields(text)[13] == "1", "Replay hallucination visibility");
                ui.playback100.active = ui.spectator = false;
            }
        }
        for (U type : {U::Protoss_Pylon, U::Protoss_Nexus, U::Protoss_Assimilator, U::Protoss_Forge, U::Protoss_Gateway, U::Protoss_Photon_Cannon}) {
            check(has(details(fixture(type, 0)), "\nshield\t"), "Missing Protoss structure shield");
            auto enemy = details(fixture(type, 1));
            check(!has(enemy, "\nshield\t") && !has(enemy, "\nweapon\t"), "Enemy building equipment leaked");
        }
        for (U type : {U::Terran_Vulture, U::Hero_Jim_Raynor_Vulture}) {
            auto* v = fixture(type, 0);
            v->vulture.spider_mine_count = 2;
            ui.st.tech_researched[0][TechTypes::Spider_Mines] = true;
            check(has(details(v), "\ncount\t13\t2\t"), "Vulture mine count missing");
            ui.st.tech_researched[0][TechTypes::Spider_Mines] = false;
            check(has(details(v), "\ncount\t") == (type == U::Hero_Jim_Raynor_Vulture), "Research/hero mine visibility");
            v->vulture.spider_mine_count = 0;
            check(!has(details(v), "\ncount\t"), "Empty Vulture mine counter");
        }
        auto* silo = fixture(U::Terran_Nuclear_Silo, 0);
        check(has(details(silo), "\ncount\t14\t0\t"), "Empty silo count missing");
        silo->building.silo.nuke = fixture(U::Terran_Nuclear_Missile, 0);
        check(has(details(silo), "\ncount\t14\t1\t"), "Stocked silo count missing");

        auto* foreign = fixture(U::Terran_Marine, 1);
        auto* neutral = fixture(U::Resource_Vespene_Geyser, 11);
        ui.st.current_minerals[1] = 612;
        ui.playback100.active = ui.spectator = true;
        ui.current_selection_clear();
        check(std::string(ui.resources()).empty(), "Empty replay selection leaked resources");
        select(neutral);
        check(std::string(ui.resources()).empty(), "Neutral replay selection leaked resources");
        select(foreign);
        auto readout = fields(ui.resources());
        check(readout[0] == "612" && readout[11] == "1", "Replay resources from wrong player");
        for (int i : {763,795,796,797}) std::cout << "STOCK " << i << " " << ui.stat_name(i) << '\n';
        close_game();
        std::cout << "PASS " << checks << " live, replay and scenario HUD checks, including resource contracts\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
