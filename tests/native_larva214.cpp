// Run against a generated gameplay113-stopped.scx and the owner's Classic MPQs.
#include "../native/runtime.cpp"
#include <iostream>
using namespace bwgame;
using U = UnitTypes;
using C = play_ui;

static void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
static unit_t* spawn(U type, int x, int y) {
    auto* unit = g_ui->create_initial_unit(g_ui->get_unit_type(type), {x, y}, 0);
    require(unit != nullptr, "fixture unit placement failed");
    unit->sprite->visibility_flags = 255;
    return unit;
}
static void selectUnit(unit_t* unit) {
    g_ui->current_selection_clear();
    g_ui->current_selection_add(unit);
    g_ui->on_selection(false);
    g_ui->refresh_card();
}
static int button(C::cmd_act action, U type = U::None) {
    g_ui->refresh_card();
    for (size_t i = 0; i < g_ui->card.size(); ++i) {
        const auto& entry = g_ui->card[i];
        if (entry.act == action && entry.ut == type && entry.enabled) return int(i);
    }
    return -1;
}
static void tap(int index) {
    require(index >= 0, "missing enabled command");
    auto token = g_ui->command_token(g_ui->card[index]);
    command(35, index, token, 0, 0);
    openbw_render(double(g_ui->st.current_frame) * 42.0);
}
static void tick(int count) {
    for (int i = 0; i < count; ++i) native_step();
}
static void morph(unit_t* parent, U target, bool cancel) {
    selectUnit(parent);
    tap(button(C::C_MORPHBLDG, target));
    tick(12);
    require(!g_ui->u_completed(parent) && parent->order_type->id == Orders::IncompleteMorphing
        && !parent->build_queue.empty() && parent->build_queue.front()->id == target,
        "tier morph did not enter live IncompleteMorphing order");
    auto before = parent->remaining_build_time;
    auto minerals = g_ui->st.current_minerals[0];
    auto gas = g_ui->st.current_gas[0];
    for (bool local : {true, false}) {
        configure_match_options113(local ? 0 : 1);
        selectUnit(parent);
        int index = button(C::C_SELECT, U::Zerg_Larva);
        require(index >= 0, "Select Larva missing during a live Hatchery-family tier morph");
        require(g_ui->card[index].key == 's', "Select Larva lost its S shortcut");
        require(button(C::C_RALLY) >= 0 && button(C::C_CANCEL) >= 0, "tier morph lost Rally or Cancel");
        require(g_ui->card[button(C::C_CANCEL)].unit == 25, "wrong morph Cancel opcode");
        require(g_ui->card.size() == 3, "tier morph exposed an unrelated building action");
        require(!std::string(g_ui->build_status()).empty(), "morph progress missing");
        tap(index);
        require(!g_ui->current_selection.empty(), "Android command-button tap did not select live larvae");
        bool foundOther = false;
        for (auto id : g_ui->current_selection) {
            auto* larva = g_ui->get_unit(id);
            require(larva && larva->owner == 0 && g_ui->unit_is(larva, U::Zerg_Larva), "selected a non-larva");
            foundOther |= larva->connected_unit != parent;
        }
        require(foundOther == !local, "larva selection ignored the configured scope");
        if (local) require(g_ui->current_selection.size() <= 3, "local larvae exceeded the native cap");
        tick(8);
    }
    require(parent->remaining_build_time < before && !g_ui->u_completed(parent)
        && parent->build_queue.front()->id == target
        && minerals == g_ui->st.current_minerals[0] && gas == g_ui->st.current_gas[0],
        "selecting larvae changed the building's order or resources");
    auto original = parent->unit_type->id;
    selectUnit(parent);
    if (cancel) {
        tap(button(C::C_CANCEL));
        tick(16);
        require(g_ui->u_completed(parent) && parent->unit_type->id == original && parent->build_queue.empty(),
            "tapping Cancel did not restore the original tier");
    } else {
        g_ui->st.cheat_operation_cwal = true;
        for (int i = 0; i < 720 && !g_ui->u_completed(parent); ++i) native_step();
        g_ui->st.cheat_operation_cwal = false;
        require(g_ui->u_completed(parent) && parent->unit_type->id == target, "tier never completed");
    }
    selectUnit(parent);
    require(button(C::C_SELECT, U::Zerg_Larva) >= 0, "completed building lost Select Larva");
}

int main(int argc, char** argv) {
    try {
        require(argc == 3, "pass Classic data directory and gameplay113-stopped.scx");
        std::string data = argv[1];
        open_archive(0, data + "/StarDat.mpq");
        open_archive(1, data + "/BrooDat.mpq");
        open_archive(2, data + "/patch_rt.mpq");
        open_archive(3, argv[2]);
        int races[8] = {0, 1}, slots[8] = {1, 2};
        configured_init(640, 480, 0, races, slots, 2, true, false, false, nullptr, false, false, true);
        g_ui->competitive = false;
        tick(16);
        auto* parent = spawn(U::Zerg_Hatchery, 740, 1460);
        auto* other = spawn(U::Zerg_Hatchery, 1220, 1420);
        spawn(U::Zerg_Spawning_Pool, 530, 1480);
        spawn(U::Zerg_Queens_Nest, 1010, 1450);
        require(g_ui->spawn_larva(parent) && g_ui->spawn_larva(other), "fixture larvae did not spawn");
        // A fresh Drone-to-Hatchery does not own any pre-existing larvae.
        auto* fresh = g_ui->create_unit(g_ui->get_unit_type(U::Zerg_Hatchery), {450, 1180}, 0);
        require(fresh && !g_ui->u_completed(fresh) && !g_ui->unit_is_morphing_building(fresh), "fresh Hatchery fixture failed");
        selectUnit(fresh);
        require(button(C::C_SELECT, U::Zerg_Larva) < 0 && button(C::C_RALLY) >= 0
            && button(C::C_CANCEL) >= 0 && g_ui->card[button(C::C_CANCEL)].unit == 24,
            "newly constructed Hatchery card changed");
        morph(parent, U::Zerg_Lair, false);
        morph(parent, U::Zerg_Hive, true);
        close_game();
        std::cout << "PASS both evolving Zerg depots, local/global Android button taps, morph completion, "
                     "cancel, independent rally, and fresh Hatchery creation\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << "\n";
        return 1;
    }
}
