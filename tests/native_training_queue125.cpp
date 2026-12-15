// Exercise card dispatch, command decoding and real production using caller-owned game data.
#include "../native/runtime.cpp"
#include <iostream>
#include <string>

using namespace bwgame;
using U = UnitTypes;
static int checks = 0;

static void check(bool value, const std::string& message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
static void select(unit_t* unit) {
    g_ui->current_selection_clear();
    g_ui->current_selection_add(unit);
    g_ui->on_selection(false);
    g_ui->refresh_card();
}
static void reset(const std::string& map) {
    close_game();
    open_archive(3, map);
    int races[8] = {2, 0, 1, 1, 1, 1, 1, 1};
    int players[8] = {1, 0, 0, 0, 0, 0, 0, 0};
    configured_init(640, 480, 0, races, players, 0, true, false, false);
    g_ui->competitive = false;
    g_ui->fog_player = -1;
    g_ui->st.current_minerals[0] = g_ui->st.current_gas[0] = 100000;
    for (auto& allowed : const_cast<game_state&>(g_ui->game_st).unit_type_allowed[0]) allowed = true;
}
static unit_t* spawn(U type, xy position = {1024, 1024}) {
    const auto* data = g_ui->get_unit_type(type);
    for (int radius = 0; radius < 24; ++radius) {
        for (int y = -radius; y <= radius; ++y) for (int x = -radius; x <= radius; ++x) {
            const xy candidate = position + xy(x * 32, y * 32);
            if (!g_ui->unit_type_can_fit_at(data, candidate)) continue;
            bool free = true;
            for (auto* other : g_ui->find_units(g_ui->square_at(candidate, 96)))
                if (!g_ui->unit_dying(other)) free = false;
            if (!free) continue;
            auto* unit = g_ui->create_completed_unit(data, candidate, 0);
            if (!unit) continue;
            g_ui->u_unset_status_flag(unit, unit_t::status_flag_disabled);
            return unit;
        }
    }
    throw std::runtime_error("Could not place producer fixture");
}
static bool train_visible(U type) {
    g_ui->refresh_card();
    return std::any_of(g_ui->card.begin(),g_ui->card.end(),[&](const auto& cmd) {
        return cmd.act==play_ui::C_TRAIN && cmd.ut==type;
    });
}
static int train_index(U type, play_ui::cmd_act action = play_ui::C_TRAIN) {
    g_ui->refresh_card();
    for (int i = 0; i < int(g_ui->card.size()); ++i)
        if (g_ui->card[i].act == action && g_ui->card[i].ut == type) return i;
    throw std::runtime_error("Missing train button for " + std::to_string(int(type)));
}
static void issue(U type, bool by_hotkey, play_ui::cmd_act action = play_ui::C_TRAIN) {
    const int index = train_index(type, action);
    const char key = g_ui->card[index].key;
    check(g_ui->card[index].enabled, "Production button is incorrectly disabled");
    check(g_ui->run_command(key, by_hotkey ? -1 : index), "Train command was not handled");
    native_step();
}
static void blocked_supply_and_queues(const std::string& map, U producer_type, U child_type) {
    reset(map);
    auto* producer = spawn(producer_type);
    if (producer_type == U::Protoss_Gateway) spawn(U::Protoss_Pylon, producer->position + xy(192, 0));
    const auto* child_type_data = g_ui->get_unit_type(child_type);
    const int race = int(g_ui->unit_race(child_type_data));
    select(producer);
    g_ui->st.supply_available[0][race] = fp1::integer(200);
    g_ui->st.supply_used[0][race] = fp1::integer(200);
    const int money = g_ui->st.current_minerals[0];
    int errors = g_ui->error_seq;
    issue(child_type, false);
    check(producer->build_queue.empty() && g_ui->st.current_minerals[0] == money,
          "An empty queue bypassed its initial supply requirement");
    check(g_ui->error_seq == errors + 1, "Empty queue did not report supply shortage");

    g_ui->st.supply_used[0][race] -= child_type_data->supply_required;
    issue(child_type, true);
    for (int i = 0; i < 20 && !producer->current_build_unit; ++i) native_step();
    check(producer->current_build_unit != nullptr, "First queued unit did not start");
    check(g_ui->st.supply_used[0][race] == fp1::integer(200), "Started unit did not use the final supply");
    errors = g_ui->error_seq;
    for (int i = 1; i < 5; ++i) {
        issue(child_type, (i & 1) != 0);
        check(producer->build_queue.size() == size_t(i + 1), "Nonempty queue rejected a supply-blocked addition");
        check(g_ui->error_seq == errors, "Appending to an existing queue reported supply shortage");
    }
    check(g_ui->st.current_minerals[0] == money - 5 * child_type_data->mineral_cost,
          "Queued production was not charged exactly once per unit");
    check(!train_visible(child_type), "Full queue still exposes its train button");
    const int paid = g_ui->st.current_minerals[0];
    check(!g_ui->run_command(play_ui::bw_train_key(child_type)), "Hidden train hotkey still dispatched");
    check(producer->build_queue.size() == 5 && g_ui->st.current_minerals[0] == paid,
          "Full queue accepted or charged for a sixth unit");
    g_ui->action_select(0, producer);
    check(!g_ui->action_train(0, child_type_data), "Direct training action exceeded queue capacity");

    const auto first_id = g_ui->get_unit_id(producer->current_build_unit);
    for (int i = 0; i < 1600 && producer->build_queue.size() == 5; ++i) native_step();
    auto* first = g_ui->get_unit(first_id);
    check(first && g_ui->u_completed(first), "First unit failed to complete; queue=" + std::to_string(producer->build_queue.size()) + " remaining=" + std::to_string(first ? first->remaining_build_time : -1) + " state=" + std::to_string(producer->secondary_order_state) + " disabled=" + std::to_string(g_ui->unit_is_disabled(producer)) + " outcome=" + std::to_string(g_ui->outcome));
    check(producer->build_queue.size() == 4, "Completion failed to advance the queue");
    for (int i = 0; i < 30; ++i) native_step();
    check(!producer->current_build_unit && producer->build_queue.size() == 4,
          "Next unit started while supply was full");
    check(g_ui->st.current_minerals[0] == paid, "Waiting production charged a second time");

    const auto producer_id = g_ui->get_unit_id(producer);
    auto save = save_game();
    restore_game(save);
    producer = g_ui->get_unit(producer_id);
    check(producer && producer->build_queue.size() == 4, "Save/load lost the waiting queue");
    select(producer);
    g_ui->st.supply_used[0][race] -= child_type_data->supply_required;
    for (int i = 0; i < 20 && !producer->current_build_unit; ++i) native_step();
    check(producer->current_build_unit != nullptr, "Waiting unit did not start after supply became available");
    check(g_ui->st.current_minerals[0] == paid, "Restarted queue charged its cost again");

    g_ui->st.current_minerals[0] = 0;
    errors = g_ui->error_seq;
    issue(child_type, true);
    check(producer->build_queue.size() == 4 && g_ui->error_seq == errors + 1,
          "Existing queue bypassed the mineral requirement");
    g_ui->st.current_minerals[0] = paid;
    if (child_type_data->gas_cost) {
        g_ui->st.current_gas[0] = 0;
        errors = g_ui->error_seq;
        issue(child_type, false);
        check(producer->build_queue.size() == 4 && g_ui->error_seq == errors + 1,
              "Existing queue bypassed the gas requirement");
    }
    std::cout << "PASS producer " << int(producer_type)
              << " empty/full/queued supply, cap5, exact payment, hotkey/touch, completion, wait and save/load\n";
}
static void card_requirements(const std::string& map) {
    reset(map);
    auto* barracks = spawn(U::Terran_Barracks);
    select(barracks);
    for (int i = 0; i < 5; ++i) barracks->build_queue.push_back(g_ui->get_unit_type(U::Terran_Marine));
    check(!train_visible(U::Terran_Marine), "Full queue still offers Marine");
    barracks->build_queue.pop_back();
    check(!g_ui->card[train_index(U::Terran_Firebat)].enabled, "Missing Academy no longer greys Firebat");
    spawn(U::Terran_Academy, {1216, 1024});
    check(g_ui->card[train_index(U::Terran_Firebat)].enabled, "Completed tech did not re-enable available production");
    const_cast<game_state&>(g_ui->game_st).unit_type_allowed[0][U::Terran_Marine] = false;
    g_ui->refresh_card();
    bool found = false;
    for (const auto& c : g_ui->card) found |= c.act == play_ui::C_TRAIN && c.ut == U::Terran_Marine;
    check(!found, "Scenario-disabled unit became producible");
    std::cout << "PASS full queue hides production and reopened slots honor prerequisites and scenario restrictions\n";
}
static void morph_and_ammunition(const std::string& map) {
    reset(map);
    auto* larva = spawn(U::Zerg_Larva);
    select(larva);
    g_ui->st.supply_available[0][0] = g_ui->st.supply_used[0][0];
    const int money = g_ui->st.current_minerals[0];
    issue(U::Zerg_Drone, false, play_ui::C_MORPH);
    check(larva->build_queue.empty() && g_ui->st.current_minerals[0] == money,
          "Larva morph bypassed its supply requirement");
    issue(U::Zerg_Overlord, true, play_ui::C_MORPH);
    check(!larva->build_queue.empty(), "Supply-free Overlord was blocked");
    for (const auto pair : {std::make_pair(U::Protoss_Carrier, U::Protoss_Interceptor),
                            std::make_pair(U::Protoss_Reaver, U::Protoss_Scarab)}) {
        reset(map);
        auto* parent = spawn(pair.first);
        g_ui->st.upgrade_levels[0][pair.first == U::Protoss_Carrier
            ? UpgradeTypes::Carrier_Capacity : UpgradeTypes::Reaver_Capacity] = 1;
        select(parent);
        g_ui->st.supply_available[0][2] = g_ui->st.supply_used[0][2];
        for (int i = 0; i < 5; ++i) issue(pair.second, i % 2, play_ui::C_FIGHTER);
        check(parent->build_queue.size() == 5, "Supply-free ammunition failed to fill its queue");
        const int paid = g_ui->st.current_minerals[0];
        g_ui->refresh_card();
        check(std::none_of(g_ui->card.begin(),g_ui->card.end(),[](const auto& c) {
            return c.act==play_ui::C_FIGHTER;
        }), "Full ammunition queue still offers production");
        g_ui->action_select(0,parent);
        g_ui->action_train_fighter(0);
        check(parent->build_queue.size() == 5 && g_ui->st.current_minerals[0] == paid,
              "Ammunition queue exceeded five or double charged");
    }
    std::cout << "PASS Larva supply gates, Overlord and supply-free Carrier/Reaver ammunition queues\n";
}
int main(int argc, char** argv) {
    try {
        check(argc == 5, "Usage: training-queue125 STARDAT BROODAT PATCH MAP");
        std::cout.setf(std::ios::unitbuf);
        open_archive(0, argv[1]); open_archive(1, argv[2]); open_archive(2, argv[3]);
        for (const auto pair : {std::make_pair(U::Terran_Barracks, U::Terran_Marine),
                                std::make_pair(U::Terran_Command_Center, U::Terran_SCV),
                                std::make_pair(U::Protoss_Nexus, U::Protoss_Probe),
                                std::make_pair(U::Protoss_Gateway, U::Protoss_Zealot),
                                std::make_pair(U::Zerg_Infested_Command_Center, U::Zerg_Infested_Terran)})
            blocked_supply_and_queues(argv[4], pair.first, pair.second);
        card_requirements(argv[4]);
        morph_and_ammunition(argv[4]);
        close_game();
        std::cout << "RESULT {\"passed\":true,\"checks\":" << checks << "}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL after " << checks << " checks: " << error.what() << '\n';
        return 1;
    }
}
