// Build with the native host test flags. Supply the original core archives and a two-player melee map.
#include "../native/runtime.cpp"
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace bwgame;

static void check(bool result, const std::string& message) {
    if (!result) throw std::runtime_error(message);
}

static unit_t* spawn(UnitTypes type, int index) {
    auto* unit = g_ui->create_completed_unit(g_ui->get_unit_type(type),
        xy(400 + 36 * (index % 30), 400 + 40 * (index / 30)), g_ui->my_player);
    check(unit && unit->sprite, "Failed to create unit type " + std::to_string(int(type)));
    unit->sprite->visibility_flags = 255;
    return unit;
}

static void select_one(unit_t* unit) {
    g_ui->select_clicked_unit220(unit, false);
    g_ui->on_selection(false);
}

static bool selected(unit_t* unit) {
    return g_ui->current_selection_is_selected(unit);
}

static void all_types(unit_t* marine) {
    // Execution of the stock 1.16.1 Shift+hotkey handler (0x4965D0).
    // The low-level handler also accepts several IDs which have no clickable sprite.
    const std::string retail_accepts =
        "1111111111111011111111111111111111110111111111111111111111111111111111111111"
        "1111111111111001100001111111100000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000000000000000000000000000000000000000000000";
    check(retail_accepts.size() == 228, "Incomplete PC expectation");
    for (int i = 0; i < 228; ++i) {
        auto* unit = spawn(UnitTypes(i), i + 1);
        const std::string where = " (unit " + std::to_string(i) + ")";
        const bool visible = !g_ui->us_hidden(unit);
        const bool groupable = retail_accepts[i] == '1';
        if (!visible) {
            select_one(marine);
            g_ui->assign_group(0);
            g_ui->groups[0].push_back(g_ui->get_unit_id(unit));
            g_ui->recall_group(0);
            check(selected(marine) && !selected(unit), "Recalled hidden member" + where);
            continue;
        }

        for (bool reverse : {false, true}) {
            auto* first = reverse ? unit : marine;
            auto* second = reverse ? marine : unit;
            select_one(first);
            g_ui->assign_group(0);
            select_one(second);
            g_ui->append_group(0);
            g_ui->recall_group(0);
            check(selected(first) && selected(second) == groupable, "Shift+number" + where);
            check(g_ui->group_count(0) == (groupable ? 2 : 1), "Group count" + where);

            select_one(first);
            g_ui->select_clicked_unit220(second, true);
            check(selected(first) && selected(second) == groupable, "Shift+click" + where);
        }
        select_one(unit);
        g_ui->assign_group(0);
        select_one(marine);
        g_ui->recall_group(0);
        check(selected(unit) && g_ui->current_selection.size() == 1, "Standalone hotkey" + where);
    }
}

static void spell_transitions(unit_t* marine) {
    auto* first = spawn(UnitTypes::Terran_Goliath, 240);
    auto* second = spawn(UnitTypes::Terran_Goliath, 241);
    select_one(first);
    g_ui->select_clicked_unit220(second, true);
    g_ui->assign_group(0);
    g_ui->lockdown_unit(first);
    g_ui->recall_group(0);
    check(selected(second) && !selected(first), "Lockdown recall included the victim");
    g_ui->lockdown_unit(second);
    select_one(marine);
    g_ui->recall_group(0);
    check(selected(marine) && g_ui->group_count(0) == 0, "Unavailable group cleared current selection");
    g_ui->remove_lockdown(first);
    g_ui->recall_group(0);
    check(selected(first) && g_ui->group_count(0) == 1, "First recovered member missing");
    g_ui->remove_lockdown(second);
    g_ui->recall_group(0);
    check(selected(first) && selected(second), "Second recovered member missing");
    select_one(marine);
    g_ui->groups[0].clear();
    g_ui->recall_group(0);
    check(selected(marine), "Empty hotkey cleared current selection");
}

int main(int argc, char** argv) {
    try {
        check(argc == 3, "Usage: native_control_groups220 CORE_MPQS TWO_PLAYER_MELEE_MAP");
        std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq");
        open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {1,1}, slots[8] = {1,2};
        configured_init(640,480,0,races,slots,2,true,false,false,nullptr,false,false,false);
        auto* marine = spawn(UnitTypes::Terran_Marine, 0);
        all_types(marine);
        spell_transitions(marine);
        std::cout << "PASS 228 type controls, both append orders, standalone hotkeys and spell recovery\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
