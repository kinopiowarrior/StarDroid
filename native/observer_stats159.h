#ifndef STARDROID_OBSERVER_STATS159_H
#define STARDROID_OBSERVER_STATS159_H

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string>
#include <utility>

// Presentation only. Include after the engine UI declarations. Called only
// while a spectator opens the statistics window; never advances simulation.
namespace observer_stats159 {
struct Job {
    int remaining = 0, total = 0, queued = 0, active = 0;
};
using Jobs = std::map<std::pair<int, int>, Job>;

inline void add(Jobs& jobs, int kind, int id, int remaining, int total,
                int queued, int active) {
    if (kind < 1 || kind > 3 || id < 0 || id >= (kind == 1 ? 228 : kind == 2 ? 44 : 61)) return;
    Job& job = jobs[{kind, id}];
    queued = std::max(0, queued); active = std::max(0, active);
    remaining = std::max(0, remaining); total = std::max(1, total);
    // Some custom data reduces build time mid-production. A bounded bar must
    // still show a real unfinished job, rather than a negative percentage.
    total = std::max(total, remaining);
    if (active && (!job.active || remaining < job.remaining)) {
        job.remaining = remaining; job.total = total;
    }
    job.queued += queued; job.active += active;
}

template<class String> std::string safe_name(const String& input, int player) {
    std::string result;
    for (unsigned char c : input) {
        if (result.size() == 128) break;
        if (c >= 32 && c != 127) result.push_back(char(c));
        else result.push_back(' ');
    }
    // Avoid cutting through a UTF-8 sequence at the wire length boundary.
    if (input.size() > 128 && !result.empty()) {
        size_t start = result.size() - 1;
        while (start && (static_cast<unsigned char>(result[start]) & 0xc0) == 0x80) --start;
        unsigned char lead = static_cast<unsigned char>(result[start]);
        size_t expected = lead < 0x80 ? 1 : lead >= 0xf0 ? 4 : lead >= 0xe0 ? 3 : lead >= 0xc0 ? 2 : 1;
        if (result.size() - start < expected) result.resize(start);
    }
    return result.empty() ? "Player " + std::to_string(player + 1) : result;
}

template<class UI> bool army_unit(const UI& ui, const bwgame::unit_t* u) {
    using U = bwgame::UnitTypes;
    if (ui.ut_building(u) || ui.ut_worker(u) || ui.ut_turret(u) || ui.ut_resource(u)
        || ui.ut_powerup(u) || ui.unit_is_special_beacon(u) || ui.u_hallucination(u)) return false;
    switch (u->unit_type->id) {
        case U::Zerg_Larva: case U::Zerg_Egg: case U::Zerg_Cocoon: case U::Zerg_Lurker_Egg:
        case U::Protoss_Interceptor: case U::Protoss_Scarab: case U::Terran_Vulture_Spider_Mine:
        case U::Terran_Nuclear_Missile: case U::Spell_Scanner_Sweep:
        case U::Special_Map_Revealer: return false;
        default: break;
    }
    // The combat-unit part of units.dat contains army/support units and heroes;
    // critters and map accessories follow it. Exclude the civilian explicitly.
    return (int(u->unit_type->id) < 89 && u->unit_type->id != U::Terran_Civilian)
        || (int(u->unit_type->id) >= 98 && int(u->unit_type->id) <= 104);
}

template<class UI, class Name> std::string snapshot(UI& ui, int view, unsigned combatants, Name name) {
    std::string out = std::to_string(ui.st.current_frame) + "\t" + std::to_string(view) + "\n";
    combatants &= 255u;
    for (int p = 0; p < 8; ++p) {
        if (!(combatants & (1u << p))) continue;
        int workers = 0, army = 0;
        Jobs jobs;
        // Units being trained are also in the owner list. Attribute them to
        // their producer once, including construction of Terran add-ons.
        std::set<const bwgame::unit_t*> produced;
        for (auto* u : bwgame::ptr(ui.st.player_units[p])) {
            if (ui.unit_dying(u) || ui.ut_worker(u) || u->build_queue.empty()) continue;
            if (u->current_build_unit && !ui.unit_dying(u->current_build_unit)) produced.insert(u->current_build_unit);
        }
        for (auto* u : bwgame::ptr(ui.st.player_units[p])) {
            if (ui.unit_dying(u) || ui.ut_turret(u)) continue;
            if (ui.u_completed(u) && !ui.archon_merging(u)) {
                if (ui.ut_worker(u) && !ui.u_hallucination(u)) ++workers;
                else if (army_unit(ui, u)) ++army;
            }
            // Worker queues are placement destinations, not production queues.
            if (ui.ut_worker(u)) continue;
            if (!u->build_queue.empty()) {
                bool first = true;
                for (const auto* type : u->build_queue) {
                    const auto* child = first ? u->current_build_unit : nullptr;
                    int remaining = child ? child->remaining_build_time : first ? u->remaining_build_time : 0;
                    bool active = first && (child || remaining > 0 || !ui.u_completed(u));
                    int count = ui.ut_two_units_in_one_egg(type) ? 2 : 1;
                    add(jobs, 1, int(type->id), remaining, type->build_time, active ? 0 : count, active ? count : 0);
                    first = false;
                }
            } else if ((!ui.u_completed(u) || ui.archon_merging(u)) && !produced.count(u)) {
                add(jobs, 1, int(u->unit_type->id), u->remaining_build_time, u->unit_type->build_time, 0, 1);
            }
            // building is a union: only inspect these members for buildings.
            if (ui.ut_building(u)) {
                if (ui.unit_is_researching(u)) {
                    auto* type = u->building.researching_type;
                    add(jobs, 2, int(type->id), u->building.upgrade_research_time, type->research_time, 0, 1);
                } else if (ui.unit_is_upgrading(u)) {
                    auto* type = u->building.upgrading_type;
                    add(jobs, 3, int(type->id), u->building.upgrade_research_time, ui.upgrade_time_cost(p, type), 0, 1);
                }
            }
        }
        int race = int(ui.st.players[p].race);
        if (race < 0 || race > 2) race = 1;
        auto field = [&](auto value) { out += '\t'; out += std::to_string(value); };
        out += "R"; field(p); field(race); field(int(ui.st.players[p].color));
        field(int(ui.st.current_minerals[p])); field(int(ui.st.current_gas[p]));
        field(std::max(0, int(ui.st.supply_used[p][race].raw_value)));
        field(std::max(0, std::min(int(ui.max_supply95(p, race).raw_value), int(ui.available_supply(p, race).raw_value))));
        field(workers); field(army); out += '\t'; out += safe_name(name(p), p); out += '\n';
        for (const auto& entry : jobs) {
            const auto& job = entry.second;
            out += "P"; field(p); field(entry.first.first); field(entry.first.second);
            field(job.remaining); field(job.active ? job.total : 0); field(job.queued); field(job.active);
            int icon = entry.first.second, label = 0;
            if (entry.first.first == 2) {
                auto* type = ui.get_tech_type(bwgame::TechTypes(entry.first.second));
                icon = type->icon; label = type->label;
            } else if (entry.first.first == 3) {
                auto* type = ui.get_upgrade_type(bwgame::UpgradeTypes(entry.first.second));
                icon = type->icon; label = type->label;
            }
            field(icon); field(label); out += '\n';
        }
    }
    return out;
}
} // namespace observer_stats159
#endif
