// Command-card energy checks must cover the selected group before targeting.
#define main retained_group_casting_main
#include "native_ums_integration89.cpp"
#undef main

static std::string fixture125;

static void setup125(unsigned options) {
    close_game();
    open_archive(3, fixture125);
    int races[8] = {2, 1, 1, 1, 1, 1, 1, 1};
    int controllers[8] = {1, 1, 0, 0, 0, 0, 0, 0};
    configured_init(640, 480, 0, races, controllers, 2, true, false, true,
        nullptr, false, false, true, nullptr, nullptr, 0, 0, 24, 0, options);
    g_ui->fog_player = -1;
    g_ui->campaign_control_lock = false;
    g_campaign->units_paused = false;
}

static unit_t* add125(UnitTypes type, int owner, xy point) {
    auto* unit = g_ui->create_initial_unit(g_ui->get_unit_type(type), point, owner);
    need89(unit != nullptr, "Unable to create casting test unit");
    unit->sprite->visibility_flags = 255;
    unit->energy = fp8::integer(250);
    if (type == UnitTypes::Terran_Comsat_Station) {
        auto* parent = g_ui->create_initial_unit(g_ui->get_unit_type(UnitTypes::Terran_Command_Center),
            point - xy(96, 64), owner);
        need89(parent != nullptr, "Unable to create Comsat parent");
        parent->building.addon = unit;
        unit->connected_unit = parent;
        need89(g_ui->addon_is_attached(unit), "Comsat attachment invalid");
    }
    return unit;
}

static void select125(std::initializer_list<unit_t*> units) {
    g_ui->current_selection_clear();
    for (auto* unit : units) g_ui->current_selection_add(unit);
    g_ui->menu = 0;
    g_ui->targeting = false;
    g_ui->refresh_card();
}

static int button125(play_ui::cmd_act action, TechTypes tech = TechTypes::None) {
    for (size_t index = 0; index < g_ui->card.size(); ++index) {
        const auto& command = g_ui->card[index];
        if (command.act == action && (tech == TechTypes::None || command.tech == tech)) {
            need89(command.enabled, "Expected usable group ability button");
            return int(index);
        }
    }
    throw std::runtime_error("Expected group ability missing from command card");
}

static void apply125() {
    auto bytes = std::move(g_ui->outgoing);
    g_ui->outgoing.clear();
    g_ui->apply_commands(g_ui->my_player, bytes.data(), bytes.size());
}

static unit_t* target125(TechTypes tech) {
    UnitTypes type = UnitTypes::Terran_Goliath;
    int owner = 1;
    switch (tech) {
    case TechTypes::Defensive_Matrix:
    case TechTypes::Hallucination:
    case TechTypes::Restoration:
    case TechTypes::Healing:
        type = UnitTypes::Terran_Marine;
        owner = 0;
        break;
    case TechTypes::Feedback:
    case TechTypes::Optical_Flare:
        type = UnitTypes::Terran_Science_Vessel;
        break;
    case TechTypes::Irradiate:
        type = UnitTypes::Terran_Marine;
        break;
    default:
        break;
    }
    auto* target = add125(type, owner, xy(1024, 256));
    target->energy = fp8::integer(100);
    target->hp /= 2;
    if (tech == TechTypes::Restoration) target->plague_timer = 100;
    return target;
}

static void require_energy_error125(int button) {
    g_ui->targeting = false;
    g_ui->outgoing.clear();
    int errors = g_ui->error_seq;
    need89(g_ui->run_command(0, button), "Ability command was not consumed");
    need89(!g_ui->targeting && g_ui->error_seq == errors + 1,
        "Ineligible group bypassed its energy warning");
    need89(g_ui->outgoing.empty(), "Rejected energy command emitted game orders");
}

static void every_spell125() {
    size_t count = 0;
    const auto* spells = play_ui::spells(count);
    unsigned covered = 0;
    setup125(0);
    for (size_t index = 0; index < count; ++index) {
        const auto spell = spells[index];
        if (spell.tech == TechTypes::None) continue;
        const int cost = g_ui->get_tech_type(spell.tech)->energy_cost;
        if (cost <= 0) continue;
        ++covered;
        // The Select command accepts a single building. Comsat energy still
        // follows the same preflight, but its order must use that supported selection.
        if (spell.caster == UnitTypes::Terran_Comsat_Station) {
            for (unsigned options : {0u, 8u}) {
                setup125(options);
                auto* station = add125(spell.caster, 0, xy(672, 256));
                station->energy = fp8::integer(cost);
                select125({station});
                int errors = g_ui->error_seq;
                need89(g_ui->run_command(0, button125(play_ui::C_SPELL, spell.tech))
                    && g_ui->targeting && g_ui->error_seq == errors,
                    "Charged Comsat could not enter targeting");
                g_ui->issue_target(xy(1024, 256));
                apply125();
                need89(station->order_type->id == spell.order,
                    "Comsat did not receive the selected Scanner Sweep order");
                station->energy = 0_fp8;
                select125({station});
                require_energy_error125(button125(play_ui::C_SPELL, spell.tech));
            }
            std::cout << "PASS spell " << int(spell.tech) << " " << spell.label << '\n';
            continue;
        }
        for (unsigned options : {0u, 8u}) {
            setup125(options);
            auto* empty = add125(spell.caster, 0, xy(256, 256));
            auto* ready = add125(spell.caster, 0, xy(672, 256));
            auto* target = target125(spell.tech);
            empty->energy = 0_fp8;
            ready->energy = fp8::integer(cost);
            select125({empty, ready});
            need89(g_ui->primary_selected() == empty, "Test did not select empty caster first");
            int button = button125(play_ui::C_SPELL, spell.tech);
            int errors = g_ui->error_seq;
            const auto command = g_ui->card[button];
            need89(options ? g_ui->run_command(command.key) : g_ui->run_command(0, button),
                "Ability activation was not handled");
            need89(g_ui->targeting && g_ui->pending_spell_order == spell.order
                && g_ui->error_seq == errors, "Empty first caster blocked a ready group member");
            g_ui->issue_target(target->position);
            apply125();
            bool received = ready->order_type->id == spell.order;
            for (const auto& queued : ready->order_queue) received |= queued.order_type->id == spell.order;
            need89(received,
                "Ready caster did not receive the selected ability through the game command stream");
            ready->energy = fp8::integer(cost) - fp8::from_raw(1);
            select125({empty, ready});
            button = button125(play_ui::C_SPELL, spell.tech);
            require_energy_error125(button);
            auto* wrong_type = add125(UnitTypes::Terran_SCV, 0, xy(1280, 256));
            select125({empty, ready, wrong_type});
            // An SCV changes this selection to the shared movement card.
            // A caster-only spell cannot be chosen from that card, even with smart casting enabled.
            const bool exposes_spell = std::any_of(g_ui->card.begin(), g_ui->card.end(), [&](const auto& command) {
                return command.act == play_ui::C_SPELL && command.tech == spell.tech;
            });
            need89(!exposes_spell && !g_ui->targeting && g_ui->outgoing.empty(),
                "Mixed selection exposed a caster-only spell or issued an order");
            ready->energy = fp8::integer(cost);
            select125({empty, ready});
            g_ui->lockdown_unit(ready);
            g_ui->refresh_card();
            need89(g_ui->current_selection.size() == 1 && g_ui->primary_selected() == empty,
                "A live Lockdown kept its target in the group");
            require_energy_error125(button125(play_ui::C_SPELL, spell.tech));
            g_ui->remove_lockdown(ready);
            select125({ready, empty});
            errors = g_ui->error_seq;
            need89(g_ui->run_command(0, button125(play_ui::C_SPELL, spell.tech))
                && g_ui->targeting && g_ui->error_seq == errors,
                "Reordering the group changed available energy");
        }
        std::cout << "PASS spell " << int(spell.tech) << " " << spell.label << '\n';
    }
    need89(covered >= 20, "Insufficient stock energy ability coverage");
    std::cout << "PASS all " << covered << " stock energy spells with classic and smart casting\n";
}

static void reported_casts125() {
    for (unsigned options : {0u, 8u}) {
        for (auto type : {UnitTypes::Protoss_Dark_Archon, UnitTypes::Terran_Battlecruiser}) {
            setup125(options);
            const auto tech = type == UnitTypes::Protoss_Dark_Archon
                ? TechTypes::Mind_Control : TechTypes::Yamato_Gun;
            auto* empty = add125(type, 0, xy(256, 256));
            auto* ready = add125(type, 0, xy(672, 256));
            auto* target = add125(UnitTypes::Terran_Goliath, 1, xy(832, 256));
            auto target_id = g_ui->get_unit_id(target);
            const auto health = target->hp;
            empty->energy = 0_fp8;
            ready->energy = fp8::integer(g_ui->get_tech_type(tech)->energy_cost);
            select125({empty, ready});
            int errors = g_ui->error_seq;
            need89(g_ui->run_command(0, button125(play_ui::C_SPELL, tech))
                && g_ui->targeting && g_ui->error_seq == errors,
                "Reported group failed to enter spell targeting");
            g_ui->issue_target(target->position);
            apply125();
            auto checkpoint = net_save();
            for (int frame = 0; frame < 300; ++frame) g_ui->state_functions::next_frame();
            auto expected = world_bytes89();
            target = g_ui->get_unit(target_id);
            need89(tech == TechTypes::Mind_Control ? target && target->owner == 0
                : !target || g_ui->unit_dying(target) || target->hp < health,
                "Reported group ability never produced its effect");
            net_restore(checkpoint);
            for (int frame = 0; frame < 300; ++frame) g_ui->state_functions::next_frame();
            compare_world89(expected, "Reported group cast diverged after loading a save");
        }
    }
    std::cout << "PASS Mind Control ownership, Yamato damage and saved cast continuation\n";
}

static void cloak125() {
    for (auto type : {UnitTypes::Terran_Ghost, UnitTypes::Terran_Wraith, UnitTypes::Hero_Infested_Kerrigan}) {
        setup125(0);
        auto* empty = add125(type, 0, xy(256, 256));
        auto* ready = add125(type, 0, xy(672, 256));
        empty->energy = 0_fp8;
        select125({empty, ready});
        int errors = g_ui->error_seq;
        need89(g_ui->run_command(0, button125(play_ui::C_CLOAK)) && g_ui->error_seq == errors,
            "Empty first caster blocked group cloak");
        apply125();
        need89(ready->secondary_order_type->id == Orders::Cloak
            && empty->secondary_order_type->id != Orders::Cloak, "Cloak selected the wrong group members");
    }
    setup125(0);
    auto* ghost = add125(UnitTypes::Terran_Ghost, 0, xy(256, 256));
    auto* wraith = add125(UnitTypes::Terran_Wraith, 0, xy(672, 256));
    ghost->energy = 0_fp8;
    select125({ghost, wraith});
    int errors = g_ui->error_seq;
    need89(g_ui->run_command(0, button125(play_ui::C_CLOAK)) && g_ui->error_seq == errors,
        "Mixed cloak group used only the first unit's tech");
    apply125();
    need89(wraith->secondary_order_type->id == Orders::Cloak, "Mixed Wraith did not cloak");
    std::cout << "PASS Ghost, Wraith, Kerrigan and mixed group cloak\n";
}

static void battery125() {
    setup125(0);
    add125(UnitTypes::Protoss_Pylon, 0, xy(512, 384));
    auto* ready = add125(UnitTypes::Protoss_Shield_Battery, 0, xy(608, 256));
    select125({ready});
    int errors = g_ui->error_seq;
    need89(g_ui->run_command(0, button125(play_ui::C_RECHARGE)) && g_ui->targeting
        && g_ui->error_seq == errors, "Charged battery could not enter targeting");
    ready->energy = 0_fp8;
    select125({ready});
    require_energy_error125(button125(play_ui::C_RECHARGE));
    std::cout << "PASS shield-battery energy\n";
}

int main(int argc, char** argv) {
    try {
        std::cout << std::unitbuf;
        need89(argc == 3, "Usage: group-casting125 CORE FIXTURE");
        core89(argv[1]);
        fixture125 = argv[2];
        reported_casts125();
        cloak125();
        battery125();
        every_spell125();
        close_game();
        std::cout << "PASS " << checks89 << " group command checks\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL " << error.what() << '\n';
        return 1;
    }
}
