// Independently authored gameplay checks using the normal retail data loader.
// Run with a classic MPQ directory and app/src/main/assets/native/weave.scx.
#include "../native/runtime.cpp"
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace bwgame;

static int checks;

static void check(bool ok, const char* message) {
    ++checks;
    if (!ok) throw std::runtime_error(message);
}

static unit_t* spawn(UnitTypes type, xy position, int owner = 0) {
    unit_t* unit = g_ui->create_completed_unit(g_ui->get_unit_type(type), position, owner);
    check(unit && unit->sprite, "unit creation");
    return unit;
}

static void select(std::initializer_list<unit_t*> units) {
    auto& group = g_ui->current_action_state.selection[0];
    group.clear();
    for (auto* unit : units) group.push_back(unit);
}

static void testCommands() {
    auto& ui = *g_ui;
    auto& game = *ui.st.game;
    action_functions command(ui.st, ui.current_action_state);
    auto* ghost = spawn(UnitTypes::Terran_Ghost, {960, 768});
    auto* wraith = spawn(UnitTypes::Terran_Wraith, {992, 768});
    auto* marine = spawn(UnitTypes::Terran_Marine, {1024, 768});
    auto* enemy = spawn(UnitTypes::Terran_Ghost, {1056, 768}, 1);
    for (auto* unit : {ghost, wraith, marine, enemy}) unit->energy = fp8::integer(100);
    auto personnel = TechTypes::Personnel_Cloaking;
    auto field = TechTypes::Cloaking_Field;
    auto siege = TechTypes::Tank_Siege_Mode;
    for (auto tech : {personnel, field, siege}) {
        game.tech_available[0][tech] = true;
        ui.st.tech_researched[0][tech] = false;
    }

    select({marine, ghost, enemy, wraith});
    check(!command.action_cloak(0), "ordinary cloak requires research");
    ui.st.tech_researched[0][personnel] = true;
    check(command.action_cloak(0), "mixed selection should cloak the ghost");
    auto after = fp8::integer(100 - ui.get_tech_type(personnel)->energy_cost);
    check(ghost->energy == after && ghost->secondary_order_type->id == Orders::Cloak,
          "cloak spends the DAT activation cost");
    check(wraith->energy == fp8::integer(100) && enemy->energy == fp8::integer(100)
          && marine->secondary_order_type->id != Orders::Cloak, "ineligible units skipped");
    check(!command.action_cloak(0) && ghost->energy == after, "duplicate packet is free");
    check(command.action_decloak(0) && ghost->energy == after
          && ghost->secondary_order_type->id == Orders::Decloak, "decloak spends no energy");
    select({wraith});
    ui.st.tech_researched[0][field] = true;
    wraith->energy = fp8::integer(ui.get_tech_type(field)->energy_cost - 1);
    check(!command.action_cloak(0), "insufficient cloak energy");
    wraith->energy = fp8::integer(100);
    ui.kill_unit(wraith);
    check(ui.unit_dying(wraith) && !ui.unit_dead(wraith), "first death frame");
    game.updated_rules194 = false;
    check(command.action_cloak(0), "legacy first-frame cloak");
    game.updated_rules194 = true;
    check(!command.action_decloak(0), "dying unit cannot decloak");
    ui.set_secondary_order(wraith, ui.get_order_type(Orders::Nothing));
    auto before = wraith->energy;
    check(!command.action_cloak(0) && wraith->energy == before, "dying unit cannot pay for cloak");

    auto* mobile = spawn(UnitTypes::Terran_Siege_Tank_Tank_Mode, {960, 896});
    auto* deployed = spawn(UnitTypes::Terran_Siege_Tank_Siege_Mode, {1120, 896});
    select({marine, deployed, mobile});
    check(!command.action_siege(0, false) && !command.action_unsiege(0, false),
          "ordinary tanks require siege research");
    ui.st.tech_researched[0][siege] = true;
    check(command.action_siege(0, false) && mobile->order_type->id == Orders::Sieging,
          "siege mobile tank");
    check(!command.action_siege(0, false), "already requested siege");
    check(command.action_unsiege(0, false) && deployed->order_type->id == Orders::Unsieging,
          "unsiege deployed tank");
    check(!command.action_unsiege(0, false), "already requested unsiege");
    ui.kill_unit(deployed);
    ui.kill_unit(mobile);
    check(!command.action_siege(0, false) && !command.action_unsiege(0, false)
          && ui.unit_dying(deployed) && ui.unit_dying(mobile), "killed tanks retain death orders");
    select({});
}

static void deposit(unit_t* worker, unit_t* depot, bool gas, int expected) {
    auto& ui = *g_ui;
    auto& bank = gas ? ui.st.current_gas[0] : ui.st.current_minerals[0];
    auto& total = gas ? ui.st.total_gas_gathered[0] : ui.st.total_minerals_gathered[0];
    const auto old_bank = bank, old_total = total;
    ui.set_unit_order(worker, ui.get_order_type(gas ? Orders::ReturnGas : Orders::ReturnMinerals));
    worker->order_target.unit = depot;
    worker->order_state = 1;
    worker->move_target.pos = worker->sprite->position;
    ui.u_unset_status_flag(worker, unit_t::status_flag_immovable);
    ui.order_ReturnMinerals(worker);
    check(bank == old_bank + expected && total == old_total + expected && !worker->carrying_flags
          && !worker->worker.resources_carried, "successful deposit at morphing depot");
}

static void testWorkers() {
    auto& ui = *g_ui;
    auto* worker = spawn(UnitTypes::Zerg_Drone, {864, 960});
    auto* hatchery = spawn(UnitTypes::Zerg_Hatchery, {960, 992});
    auto* lair = spawn(UnitTypes::Zerg_Lair, {1216, 992});
    auto* mineral = spawn(UnitTypes::Resource_Mineral_Field, {1120, 1120}, 11);
    auto* refinery = spawn(UnitTypes::Terran_Refinery, {864, 1152});
    ui.u_unset_status_flag(hatchery, unit_t::status_flag_completed);
    check(!ui.unit_is_active_resource_depot(hatchery), "new Hatchery is not a depot yet");
    hatchery->build_queue.push_back(ui.get_unit_type(UnitTypes::Zerg_Lair));
    ui.u_unset_status_flag(lair, unit_t::status_flag_completed);
    lair->build_queue.push_back(ui.get_unit_type(UnitTypes::Zerg_Hive));
    check(ui.unit_is_active_resource_depot(hatchery) && ui.unit_is_active_resource_depot(lair),
          "both tech morphs remain working depots");
    ui.set_unit_resources(mineral, 3);
    ui.unit_gather_resources_from(worker, mineral);
    check(ui.unit_dying(mineral) && worker->worker.resources_carried == 3
          && worker->carrying_flags == 2, "last partial mineral load");
    deposit(worker, hatchery, false, 3);
    ui.set_unit_resources(refinery, 8);
    ui.unit_gather_resources_from(worker, refinery);
    check(refinery->building.resource.resource_count == 0 && worker->worker.resources_carried == 8,
          "last full gas load");
    deposit(worker, lair, true, 8);
    ui.unit_gather_resources_from(worker, refinery);
    check(worker->worker.resources_carried == 2 && worker->carrying_flags == 1,
          "depleted refinery still supplies two");
    deposit(worker, hatchery, true, 2);

    auto* waiting = spawn(UnitTypes::Terran_SCV, {768, 1152});
    auto* active = spawn(UnitTypes::Terran_SCV, {768, 1200});
    for (auto* scv : {active, waiting}) {
        ui.set_unit_order(scv, ui.get_order_type(Orders::WaitForGas));
        scv->order_target.unit = refinery;
        ui.order_WaitForGas(scv);
    }
    auto& resource = refinery->building.resource;
    check(resource.is_being_gathered && active->worker.is_gathering
          && active->order_type->id == Orders::HarvestGas, "gas claim starts harvest");
    check(!resource.gather_queue.empty() && &resource.gather_queue.front() == waiting,
          "second worker waits in refinery queue");
    ui.order_GatherWaitInterrupted(waiting);
    check(resource.gather_queue.empty() && !waiting->worker.gather_target && resource.is_being_gathered,
          "wait cancellation unlinks worker and preserves active claim");
    ui.order_HarvestGas(active);
    check(ui.us_hidden(active) && active->main_order_timer == 37
          && active->worker.gather_target == refinery && resource.is_being_gathered,
          "hidden gas worker retains claim through harvest");
    ui.kill_unit(active);
    ui.order_Die(active);
    check(!resource.is_being_gathered && !active->worker.gather_target,
          "hidden worker death releases the refinery claim");
}

int main(int argc, char** argv) {
    if (argc != 3) return 2;
    try {
        std::filesystem::path data(argv[1]);
        open_archive(0, (data / "StarDat.mpq").string());
        open_archive(1, (data / "BrooDat.mpq").string());
        open_archive(2, (data / "patch_rt.mpq").string());
        open_archive(3, argv[2]);
        int races[] = {1, 1, 1, 1, 1, 1, 1, 1};
        int controllers[] = {1, 0, 0, 0, 0, 0, 0, 0};
        configured_init(640, 480, 0, races, controllers, 2, true, false, false);
        check(g_ui && g_ui->game_st.updated_rules194, "live match rules");
        testCommands();
        testWorkers();
        std::cout << "PASS " << checks << " checks: cloak, tank modes, worker and depot morphs\n";
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << checks << " " << e.what() << '\n';
        return 1;
    }
}
