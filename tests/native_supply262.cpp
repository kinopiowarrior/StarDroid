// A virtual supply cap must not invent extra race counters on the resource HUD.
#define main resource11_main
#include "native_resource_hud11.cpp"
#undef main

int main(int argc, char** argv) {
    try {
        check(argc == 2, "Usage: native_supply262 CORE_MPQ_DIRECTORY");
        const std::string core = argv[1];
        open_archive(0, core + "/STARDAT.MPQ");
        open_archive(1, core + "/BROODAT.MPQ");
        open_archive(2, core + "/patch_rt.mpq");
        open_archive(3, "app/src/main/assets/native/weave.scx");
        int failures = 0;
        for (int primary = 0; primary < 3; ++primary) {
            int races[8]{primary, 1}, slots[8]{1, 2};
            configured_init(640, 480, 0, races, slots, 0, true, false, false);
            auto& ui = *g_ui;
            const int owner = ui.my_player;
            const int second = (primary + 1) % 3, third = (primary + 2) % 3;
            auto& used = ui.st.supply_used[owner];
            auto& provided = ui.st.supply_available[owner];
            auto mask = [&]() { return std::stoi(fields(ui.resources()).at(4)); };
            const int single = 1 << primary;
            check(int(ui.st.players[owner].race) == primary, "Wrong starting race");
            const int initial = mask();
            ui.set_test_unlimited_supply(true);
            const int enabled = mask();
            std::cout << "race=" << primary << " before=" << initial << " unlimited=" << enabled << std::endl;
            if (initial != single || enabled != single) ++failures;
            for (int race = 0; race < 3; ++race) {
                check(ui.available_supply(owner, race) == fp1::integer(200), "Effective cap changed");
                check(fields(ui.resources()).at(6 + 2 * race) == "200", "HUD cap changed");
                used[race] = provided[race] = fp1::zero();
            }
            if (enabled != single) { close_game(); continue; }
            check(mask() == single, "Lost main counter with no providers");
            used[second] = fp1::from_raw(1);
            check(mask() == (single | 1 << second), "Missing used-only race");
            check(fields(ui.resources()).at(5 + 2 * second) == "1", "Fractional usage lost");
            provided[third] = fp1::integer(8);
            check(mask() == 7, "Missing provider-only race");
            used[second] = fp1::zero();
            check(mask() == (single | 1 << third), "Stale used-only race");
            ui.st.game->eud_enabled95 = true;
            ui.st.eud_supply_max95[owner][third] = fp1::integer(80);
            check(fields(ui.resources()).at(6 + 2 * third) == "80", "Scenario cap ignored");
            ui.st.game->eud_enabled95 = false;
            ui.spectator = true;
            check(mask() == (1 << third), "Spectator inherited cheat");
            ui.spectator = false;
            ui.set_test_unlimited_supply(false);
            check(mask() == (1 << third), "Off-state changed");
            check(provided[third] == fp1::integer(8) && provided[primary] == fp1::zero(), "Provider totals changed");
            check(fields(ui.resources()).at(6 + 2 * third) == "8", "Cap persisted when disabled");
            close_game();
        }
        check(failures == 0, "Unexpected race counters in single-race game");
        std::cout << "PASS " << checks << " supply HUD checks\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
