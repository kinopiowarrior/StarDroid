// Actual production card/dispatch/selection/order code, with asset-free synthetic
// engine records. This test does not replace any of those production functions.
#include "sandbox.h"
#include <iostream>
#include <set>
#include <stdexcept>
namespace bwgame { namespace ui {
void log_str(a_string s) { std::cerr << s; }
void fatal_error_str(a_string s) { throw std::runtime_error(s); }
} }
// No sound device is needed for a command-card test. The production backend is
// linked unchanged; only its external host audio endpoints are inert.
extern "C" {
int js_sound_load(const void*, unsigned) { return -1; }
void js_sound_free(int) {}
void js_sound_play(int, int, int, int) {}
int js_sound_is_playing(int) { return 0; }
void js_sound_stop(int) {}
void js_sound_set_volume(int, int) {}
}
using namespace bwgame;
using U = UnitTypes;
static int checks = 0, cases = 0;
static void need(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
struct Fixture {
    std::unique_ptr<global_state> global = std::make_unique<global_state>();
    std::unique_ptr<game_state> game = std::make_unique<game_state>();
    std::unique_ptr<state> sim = std::make_unique<state>();
    std::deque<sprite_t> sprites;
    std::unique_ptr<play_ui> view;
    size_t next = 0;
    Fixture() {
        sim->global = global.get(); sim->game = game.get();
        global->order_types.vec.resize(189);
        for (int n = 0; n < 189; ++n) global->order_types.vec[n].id = Orders(n);
        game->unit_types.vec.resize(228);
        for (int n = 0; n < 228; ++n) {
            auto& t = game->unit_types.vec[n]; t.id = U(n);
            t.group_flags = GroupFlags::Zerg; t.armor_upgrade = UpgradeTypes::None;
            t.hitpoints = 100_fp8;
        }
        for (U id : {U::Zerg_Hatchery, U::Zerg_Lair, U::Zerg_Hive, U::Zerg_Evolution_Chamber})
            game->unit_types.vec[int(id)].flags = unit_type_t::flag_building;
        game->tech_types.vec.resize(44);
        for (int n = 0; n < 44; ++n) {
            auto& t = game->tech_types.vec[n]; t.id = TechTypes(n); t.research_time = 240;
        }
        game->upgrade_types.vec.resize(61);
        for (int n = 0; n < 61; ++n) {
            auto& t = game->upgrade_types.vec[n]; t.id = UpgradeTypes(n); t.time_cost_base = 240;
        }
        game_player player; player.set_st(*sim);
        view = std::make_unique<play_ui>(std::move(player), 0, race_t::zerg);
        view->exit_on_close = false; view->campaign_speech_muted = true;
        view->fog_player = -1;
        // A valid empty TBL keeps the test independent of proprietary labels.
        view->eud96_stat_raw96 = {0, 0};
        sim->current_minerals[0] = 500; sim->current_gas[0] = 300;
    }
    unit_t* add(U type, int owner = 0, unit_t* parent = nullptr) {
        const size_t index = next++;
        auto* u = sim->units_container.get(index, false);
        // unit_t intentionally leaves retail bytes uninitialized. Zero its fresh
        // storage before reconstructing members, then set the controlled fields.
        u->~unit_t(); std::memset(static_cast<void*>(u), 0, sizeof(*u)); new (u) unit_t;
        u->index = index; u->unit_id_generation = 1; u->owner = owner;
        u->unit_type = view->get_unit_type(type); u->hp = 100_fp8;
        sprites.emplace_back(); u->sprite = &sprites.back(); u->sprite->visibility_flags = 255;
        u->order_type = view->get_order_type(Orders::Nothing);
        u->secondary_order_type = view->get_order_type(Orders::Nothing);
        u->status_flags = unit_t::status_flag_completed;
        if (view->ut_building(u)) u->status_flags |= unit_t::status_flag_grounded_building;
        u->connected_unit = parent;
        sim->player_units[owner].push_back(*u);
        return u;
    }
    void busy(unit_t* u, bool upgrade) {
        u->building.upgrade_research_time = 120;
        u->order_type = view->get_order_type(upgrade ? Orders::Upgrade : Orders::ResearchTech);
        if (upgrade) {
            u->building.upgrading_type = view->get_upgrade_type(UpgradeTypes::Pneumatized_Carapace);
            u->building.upgrading_level = 1;
            sim->upgrade_upgrading[u->owner][UpgradeTypes::Pneumatized_Carapace] = true;
        } else {
            u->building.researching_type = view->get_tech_type(TechTypes::Burrowing);
            sim->tech_researching[u->owner][TechTypes::Burrowing] = true;
        }
    }
    void select(unit_t* u) {
        view->current_selection_clear(); view->current_selection_add(u); view->menu = 0; view->refresh_card();
    }
    int larvaIndex() const {
        for (size_t i = 0; i < view->card.size(); ++i) {
            const auto& c = view->card[i];
            if (c.act == play_ui::C_SELECT && c.ut == U::Zerg_Larva) return int(i);
        }
        return -1;
    }
    int cancelOpcode() const {
        for (const auto& c : view->card) if (c.act == play_ui::C_CANCEL && c.key == '\x1b' && c.enabled) return c.unit;
        return -1;
    }
};
static void selectionCase(U type, bool upgrade, bool local, bool indexInput) {
    ++cases; Fixture f; auto& ui = *f.view;
    auto* parent = f.add(type); auto* other = f.add(U::Zerg_Hatchery); f.busy(parent, upgrade);
    auto* hidden = f.add(U::Zerg_Larva, 0, parent); hidden->sprite->flags |= sprite_t::flag_hidden;
    auto* dying = f.add(U::Zerg_Larva, 0, parent); dying->order_type = ui.get_order_type(Orders::Die);
    auto* foreign = f.add(U::Zerg_Larva, 1, parent);
    auto* wrong = f.add(U::Zerg_Drone, 0, parent);
    std::vector<unit_t*> attached, unrelated;
    for (int n = 0; n < 4; ++n) attached.push_back(f.add(U::Zerg_Larva, 0, parent));
    for (int n = 0; n < 14; ++n) unrelated.push_back(f.add(U::Zerg_Larva, 0, other));
    ui.original_larvae_selection = local; f.select(parent);
    int index = f.larvaIndex();
    need(index >= 0, "Select Larva missing while parent researches/upgrades");
    need(ui.card.size() == 3 && std::any_of(ui.card.begin(), ui.card.end(), [](const auto& c) {
        return c.act == play_ui::C_RALLY && c.key == 'r';
    }), "Busy parent lost Rally alongside Select Larva and Cancel");
    need(ui.card[index].enabled && ui.card[index].key == 's', "Select Larva is disabled or loses its hotkey");
    need(f.cancelOpcode() == (upgrade ? 51 : 49), "Research/upgrade Cancel opcode changed");
    auto status = std::string(ui.build_status());
    need(!status.empty(), "Busy progress panel missing");
    auto* research = parent->building.researching_type; auto* upgrading = parent->building.upgrading_type;
    auto* order = parent->order_type;
    need(indexInput ? ui.run_command(0, index) : ui.run_command('s'), "Larva input was not dispatched");
    need(ui.current_selection.size() == (local ? 3 : 12), "Larva scope/cap changed");
    for (auto id : ui.current_selection) {
        auto* u = ui.get_unit(id);
        need(u && ui.unit_is(u, U::Zerg_Larva) && u->owner == 0, "Wrong unit selected");
        need(u != hidden && u != dying && u != foreign && u != wrong, "Invalid larva candidate selected");
        if (local) need(u->connected_unit == parent, "Local mode selected unrelated larvae");
    }
    if (!local) {
        bool includesOther = false;
        for (auto id : ui.current_selection) includesOther |= ui.get_unit(id)->connected_unit == other;
        need(includesOther, "Global mode lost other Hatchery larvae");
    }
    need(ui.outgoing.empty(), "Selecting larvae emitted a game order");
    need(parent->order_type == order && parent->building.researching_type == research
        && parent->building.upgrading_type == upgrading && parent->building.upgrade_research_time == 120,
        "Selecting larvae changed research/upgrade progress");
    need(f.sim->current_minerals[0] == 500 && f.sim->current_gas[0] == 300, "Selection changed resources");
    need(upgrade ? f.sim->upgrade_upgrading[0][UpgradeTypes::Pneumatized_Carapace]
        : f.sim->tech_researching[0][TechTypes::Burrowing], "Selection cleared active research flag");
    // Execute the real production order after the selection changes. The busy
    // building must continue independently from the selected larvae.
    if (upgrade) ui.order_Upgrade(parent); else ui.order_ResearchTech(parent);
    need(parent->building.upgrade_research_time == 119 && parent->order_type == order,
        "Research/upgrade stopped after larva selection");
    f.select(parent);
    need(f.larvaIndex() >= 0 && f.cancelOpcode() == (upgrade ? 51 : 49), "Returning to parent lost its busy card");
    need(!std::string(ui.build_status()).empty(), "Returning to parent lost progress panel");
    // The independent Cancel action remains an actual correct packet.
    a_vector<uint8_t> expected; bw_cmd cmd(expected);
    uint32_t raw = ui.get_unit_id(parent).raw_value; cmd.select(&raw, 1); cmd.bare(upgrade ? 51 : 49);
    need(ui.run_command('\x1b') && ui.outgoing == expected, "Cancel dispatch changed");
}
static void boundaries(U type) {
    ++cases; Fixture f; auto& ui = *f.view;
    auto* parent = f.add(type); auto* other = f.add(U::Zerg_Hatchery);
    f.add(U::Zerg_Larva, 0, other); f.busy(parent, false); f.select(parent);
    need(f.larvaIndex() >= 0 && ui.run_command('s'), "Empty parent lost Select Larva");
    need(ui.current_selection.empty() && parent->building.upgrade_research_time == 120,
        "Empty local selection selected unrelated larvae or cancelled research");
    need(ui.outgoing.empty(), "Empty selection emitted a game order");
    parent->status_flags &= ~unit_t::status_flag_completed; f.select(parent);
    need(f.larvaIndex() < 0 && f.cancelOpcode() == 49, "Unfinished busy fixture acquired Select Larva");
    parent->status_flags |= unit_t::status_flag_completed;
    parent->status_flags &= ~unit_t::status_flag_grounded_building; f.select(parent);
    need(f.larvaIndex() < 0, "Ungrounded busy fixture acquired Select Larva");
    parent->status_flags |= unit_t::status_flag_grounded_building; f.select(parent);
    ui.observer159 = true; ui.refresh_card();
    need(ui.card.empty() && ui.run_command('s') && ui.outgoing.empty(), "Observer acquired a gameplay command");
    ui.observer159 = false; ui.defeated_observer169 = true; ui.refresh_card();
    need(ui.card.empty() && ui.run_command('s') && ui.outgoing.empty(), "Defeated observer acquired a gameplay command");
    ui.defeated_observer169 = false;
    auto* enemy = f.add(type, 1); f.busy(enemy, true); f.select(enemy);
    need(ui.card.empty() && !ui.run_command('s'), "Enemy parent exposes Select Larva");
    parent->building.researching_type = nullptr;
    parent->status_flags &= ~unit_t::status_flag_completed;
    if (type != U::Zerg_Hive) {
        parent->order_type = ui.get_order_type(Orders::IncompleteMorphing);
        parent->build_queue.push_back(ui.get_unit_type(type == U::Zerg_Hatchery ? U::Zerg_Lair : U::Zerg_Hive));
        f.select(parent);
        need(f.larvaIndex() >= 0 && f.cancelOpcode() == 25, "Tier morph lost Select Larva or Cancel Morph");
        parent->build_queue.clear();
    }
    if (type == U::Zerg_Hatchery) {
        parent->order_type = ui.get_order_type(Orders::IncompleteBuilding);
        f.select(parent);
        need(f.larvaIndex() < 0 && f.cancelOpcode() == 24, "New Hatchery construction card changed");
    }
}
int main() {
    try {
        for (U type : {U::Zerg_Hatchery, U::Zerg_Lair, U::Zerg_Hive}) {
            for (bool upgrade : {false, true}) for (bool local : {false, true}) for (bool index : {false, true})
                selectionCase(type, upgrade, local, index);
            boundaries(type);
        }
        ++cases; Fixture f; auto* chamber = f.add(U::Zerg_Evolution_Chamber); f.busy(chamber, true); f.select(chamber);
        need(f.view->card.size() == 1 && f.larvaIndex() < 0 && f.cancelOpcode() == 51,
            "Unrelated researching building acquired Select Larva");
        std::cout << "RESULT {\"passed\":true,\"cases\":" << cases << ",\"checks\":" << checks << "}\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL " << e.what() << "\n"; return 1;
    }
}
