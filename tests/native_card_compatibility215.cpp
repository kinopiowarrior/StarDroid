// Compiled by run_card_compatibility215.py together with the existing scenario cases.
#include "ums_cases.cpp"
#include "replay_cases.cpp"
#include "observer_cases.cpp"

static void checkBuildingOverrides(const std::string& map, const std::string& expectedIds) {
    map89(map);
    for (int i = 0; i != 24; ++i) native_step();
    std::istringstream ids(expectedIds);
    int id, count = 0;
    while (ids >> id) {
        auto* unit = find89(static_cast<UnitTypes>(id), 0);
        if (!unit) throw std::runtime_error("Missing fixture structure " + std::to_string(id));
        auto& ui = *g_campaign;
        ui.current_selection_clear();
        ui.current_selection_add(unit);
        ui.refresh_card();
        if (ui.card.size() != 3)
            throw std::runtime_error("Stock commands replaced the authored card for structure " + std::to_string(id));
        auto before = sync89();
        auto outgoing = ui.outgoing;
        for (int slot = 0; slot != 3; ++slot) {
            const auto& button = ui.card[slot];
            need89(button.eud_slot95 == 6 + slot && button.act == play_ui::C_EUD_REPLAY100 &&
                !button.enabled, "Map-defined button moved, changed action, or became executable");
            command(35, slot, ui.command_token(button), 0, 0);
            openbw_render(0.);
            need89(sync89() == before && ui.outgoing == outgoing, "Disabled command changed simulation");
        }
        ++count;
    }
    need89(count == 42, "Incomplete building override fixture");
    auto& ui = *g_campaign;
    // A scenario can start construction while its replacement card is active.
    // Send the normal build order and wait for the engine to create the add-on.
    auto* factory = find89(UnitTypes::Terran_Factory, 0);
    auto* shop = ui.get_unit_type(UnitTypes::Terran_Machine_Shop);
    ui.current_selection_clear();
    ui.current_selection_add(factory);
    ui.sync_selection();
    ui.st.current_minerals[0] = ui.st.current_gas[0] = 500;
    auto origin = factory->sprite->position - factory->unit_type->placement_size / 2;
    ui.cmd_build(Orders::PlaceAddon, shop, (origin.x + 16 + shop->addon_position.x) / 32,
                 (origin.y + 16 + shop->addon_position.y) / 32);
    for (int frame = 0; frame < 180 && !ui.unit_is_building_addon(factory); ++frame) native_step();
    need89(ui.unit_is_building_addon(factory), "Factory did not start constructing its Machine Shop");
    ui.refresh_card();
    need89(ui.card.size() == 3, "Busy state replaced the Factory's authored card");
    for (const auto& button : ui.card)
        need89(button.act == play_ui::C_EUD_REPLAY100 && !button.enabled, "Busy Factory exposed a stock order");

    auto* enemy = find89(UnitTypes::Terran_Factory, 6);
    need89(enemy != nullptr, "Opponent-owned Factory is missing from the map");
    auto before = sync89();
    auto outgoing = ui.outgoing;
    int oldToken = ui.command_token(ui.card.front());
    ui.current_selection_clear();
    ui.current_selection_add(enemy);
    ui.refresh_card();
    need89(ui.card.empty(), "Inspecting an enemy displayed an executable custom or stock card");
    command(35, 0, oldToken, 0, 0);
    openbw_render(0.);
    need89(sync89() == before && ui.outgoing == outgoing, "Enemy inspection accepted a stale command");
    ui.current_selection_clear();
    ui.refresh_card();
    need89(ui.card.empty(), "Clearing selection retained a card");
    std::cout << "PASS " << count << " structures retained all 126 authored rows, including a Factory actively adding on. Enemy inspection and empty selection were read-only\n";
}

int main(int argc, char** argv) {
    try {
        std::cout << std::unitbuf;
        need89(argc >= 4, "Expected test mode, core data directory and fixture path");
        std::string mode = argv[1];
        if (mode == "ums") return umsCases(argc - 1, argv + 1);
        if (mode == "replay") return replayCases(argc - 1, argv + 1);
        core89(argv[2]);
        if (mode == "buildings" && argc == 5) checkBuildingOverrides(argv[3], argv[4]);
        else if (mode == "observer") {
            maps159 = argv[3];
            input159();
            replay159();
            std::cout << "PASS " << checks89 << " observer input, card isolation and replay checks\n";
        } else throw std::runtime_error("Unknown compatibility case");
        close_game();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
