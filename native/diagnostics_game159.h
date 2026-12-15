#ifndef STARDROID_DIAGNOSTICS_GAME159_H
#define STARDROID_DIAGNOSTICS_GAME159_H
#include "diagnostics_observer159.h"

// Include after the prepared engine. All queries run on its owner thread, once
// per 48 advancing simulation frames. No detector is serialized or synchronized.
namespace native_diagnostics159 {
inline Observations& observations() { static Observations value; return value; }
inline void reset_game() { observations().reset(); }
inline bool wait_opcode(unsigned op) {
    return op == 9 || op == 10 || op == 13 || op == 14 || op == 62 || op == 71 || op == 76 || op == 78;
}
inline void poll(bwgame::play_ui* ui, bwgame::campaign_ai* ai) noexcept {
    if (!enabled() || !ui || ui->paused || ui->outcome) return;
    try {
        const int64_t frame = ui->st.current_frame;
        auto& seen = observations();
        if (!seen.due(frame)) return;
        // EUD maps can deliberately rewrite orders, speeds and data structures.
        // Timing remains recorded there; ordinary-game heuristics do not apply.
        if (ui->game_st.eud_enabled95) return;
        for (int owner = 0; owner < 8; ++owner) {
            unsigned examined = 0, sampled = 0;
            for (auto* unit : bwgame::ptr(ui->st.player_units[owner])) {
                // Hard work caps, including in enormous maps. This is a sample,
                // not a complete scan of every unit in the game.
                if (++examined > 256 || sampled >= 32) break;
                if (!unit->sprite || !unit->order_type || ui->unit_dying(unit)
                    || ui->ut_building(unit) || ui->ut_turret(unit) || !ui->u_completed(unit)
                    || ui->us_hidden(unit) || ui->u_burrowed(unit) || ui->unit_is_disabled(unit)
                    || !ui->u_can_move(unit)) continue;
                ++sampled;
                const auto order = unit->order_type->id;
                const bool move = order == bwgame::Orders::Move || order == bwgame::Orders::AttackMove;
                // An AttackMove unit can correctly stop to fire. Only ordinary
                // Move produces a stationary hint; attack movement can still
                // participate in the alternating-order observation.
                seen.unit(frame, ui->get_unit_id(unit).raw_value, owner, int(order),
                    unit->position.x, unit->position.y, unit->order_target.pos.x,
                    unit->order_target.pos.y, move && !unit->order_target.unit, order == bwgame::Orders::Move);
            }
        }
        if (!ai) return;
        unsigned scanned = 0;
        for (const auto& thread : ai->threads) {
            if (++scanned > 128) break;
            if (thread.done || thread.owner < 0 || thread.owner >= 8 || thread.file < 0 || thread.file >= 2
                || thread.pc < 4 || thread.wake <= ai->ai_clock || int64_t(thread.wake) - ai->ai_clock > 60
                || size_t(thread.pc) >= ai->ai_script_size96(unsigned(thread.file))) continue;
            const unsigned op = ai->ai_script_byte96(unsigned(thread.file), size_t(thread.pc));
            if (!wait_opcode(op)) continue;
            seen.script(frame, thread.id, thread.owner, thread.file, thread.town_index, thread.pc, int(op));
        }
    } catch (...) {} // Observability never changes the live game's error state.
}
} // namespace native_diagnostics159
#endif
