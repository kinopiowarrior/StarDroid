// Host-only projections for raw unit lists and portable fields of SCRECBIN 0.1.
#pragma once
#include "state203_base.h"

namespace state203 {
static std::string unit_lists203() {
    Bytes out;
    for (const auto* list : {&g_ui->st.visible_units, &g_ui->st.hidden_units}) {
        std::vector<unsigned> slots;
        for (const auto& unit : *list) slots.push_back(slot(&unit));
        out.put(slots.size(), 4);
        for (auto identifier : slots) out.put(identifier, 2);
    }
    return out.data;
}

// Prefix of TriggersSampleDefinition. Storm transport IDs are specific to a session.
static std::string trigger_fields203() {
    Bytes out;
    const auto& st = g_ui->st;
    out.put(st.trigger_timer, 2);
    for (unsigned owner=0; owner<8; ++owner) {
        out.put(st.trigger_waiting[owner], 1);
        out.put(st.trigger_wait_timers[owner], 4);
    }
    out.put(native_replay::is_active(), 1);
    return out.data;
}

static std::string eud_fields203() {
    Bytes out;
    const auto& e = g_ui->st.eud95;
    out.put(g_ui->game_st.eud_enabled95, 1);
    out.put(e.initialized, 1);
    out.put(e.recovered109, 4);
    out.put(e.first_recovery_kind195, 4);
    out.put(e.first_recovery_address195, 4);
    out.put(e.first_recovery_frame195, 4);
    // Read selected map-facing DWORDs through the same virtual address space
    // the EUD conditions use. These are never native process addresses.
    if (g_campaign && g_ui->game_st.eud_enabled95 && e.initialized) {
        for (uint32_t address : {
                0x58a364u, 0x58a364u+48*50, 0x58a364u+48*50+4,
                0x58a364u+48*51, 0x58a364u+48*51+4, 0x6509b0u,
                0x6cddc0u, 0x6cddc4u, 0x6cddc8u}) {
            out.put(address, 4);
            out.put(g_campaign->eud95_read(address), 4);
        }
    }
    return out.data;
}

// AI player records and raw region tables differ between codebases. The unit
// and game clock fields below have explicit counterparts in AiSampleDefinition.
static std::string ai_fields203() {
    Bytes out;
    out.put(g_ui->game_st.regions.regions.size(), 4);
    out.put(g_ui->scenario_elapsed_seconds(), 4);
    const auto& pool = g_ui->st.units_container;
    std::vector<const bwgame::unit_t*> live;
    for (size_t offset=0; offset<pool.size; ++offset) {
        auto u = pool.try_get(pool.index_for(offset));
        if (u && u->sprite) live.push_back(u);
    }
    std::sort(live.begin(),live.end(),[](auto a, auto b) {return slot(a)<slot(b);});
    out.put(live.size(), 4);
    for (auto u : live) {
        out.put(slot(u), 4); out.put(int(u->unit_type->id), 4); out.put(u->owner, 4);
        out.put(u->status_flags, 4); out.put(slot(u->auto_target_unit), 4);
        out.put(uint16_t(u->air_strength), 4); out.put(uint16_t(u->ground_strength), 4);
        out.put(int(u->order_type->id), 4); out.put(u->order_state, 4);
        out.put(slot(u->order_target.unit), 4);
        out.put(int16_t(u->order_target.pos.x), 4); out.put(int16_t(u->order_target.pos.y), 4);
        out.put(uint16_t(u->position.x), 4); out.put(uint16_t(u->position.y), 4);
        out.put(u->secondary_order_type ? int(u->secondary_order_type->id) : int(bwgame::Orders::Nothing), 4);
    }
    return out.data;
}
}

static std::map<int,std::string> extra203() {
    auto result = std::map<int,std::string>{
        {7,state203::unit_lists203()}, {0x8009,state203::trigger_fields203()},
        {0x800a,state203::eud_fields203()}, {0x800c,state203::ai_fields203()}
    };
    // Ordinary maps have the recorder's zero mode, null emulator, three
    // absent nodes and no regions. Active native object addresses have no
    // portable representation, so active maps only get map-visible fields.
    if (!g_ui->game_st.eud_enabled95) {
        result[10]=std::string(19, '\0');
        result[11]=std::string(4, '\0');
    }
    return result;
}
