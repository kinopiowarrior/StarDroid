#ifndef STARDROID_DIAGNOSTICS_OBSERVER159_H
#define STARDROID_DIAGNOSTICS_OBSERVER159_H
#include "diagnostics159.h"
#include <cstdlib>

namespace native_diagnostics159 {
// A bounded, engine-independent sampler. Call only on the simulation/render
// owner thread. Generation-bearing unit handles prevent confusing reused slots.
// Sparse samples deliberately produce hints rather than claims of broken AI.
class Observations {
    struct Unit {
        uint32_t id = 0; int owner = -1, order = -1, previous = -1;
        int x = 0, y = 0, target_x = 0, target_y = 0, switches = 0;
        int64_t seen = -1, still_since = 0, window = 0, last_hint = -1440;
    };
    struct Script {
        uint32_t id = 0; int owner = -1, file = -1, town = -1, pc = -1;
        int64_t seen = -1, since = 0, last_hint = -3600;
    };
    std::array<Unit, 512> units_{};
    std::array<Script, 256> scripts_{};
    uint64_t generation_ = 0;
    int64_t last_frame_ = -1;
    static int64_t distance(int x0, int y0, int x1, int y1) {
        return std::llabs(int64_t(x0) - x1) + std::llabs(int64_t(y0) - y1);
    }
public:
    void reset() { units_ = {}; scripts_ = {}; last_frame_ = -1; generation_ = recorder().generation(); }
    bool due(int64_t frame) {
        if (!enabled() || frame < 0) return false;
        if (generation_ != recorder().generation() || frame < last_frame_) reset();
        if (last_frame_ >= 0 && frame - last_frame_ < 48) return false;
        last_frame_ = frame;
        return true;
    }
    void unit(int64_t frame, uint32_t id, int owner, int order, int x, int y,
              int target_x, int target_y, bool moving_order, bool stationary_order = true) {
        if (!enabled() || !id || owner < 0 || owner >= 8) return;
        auto& s = units_[(id * 2654435761u) % units_.size()];
        if (s.id != id || s.owner != owner || frame < s.seen || frame - s.seen > 144) {
            s = {}; s.id = id; s.owner = owner; s.order = order;
            s.x = x; s.y = y; s.target_x = target_x; s.target_y = target_y;
            s.seen = s.still_since = s.window = frame;
            return;
        }
        s.seen = frame;
        const bool travelled = distance(x, y, s.x, s.y) >= 8;
        if (travelled || frame - s.window > 480) {
            s.x = x; s.y = y; s.window = frame; s.switches = 0; s.previous = -1;
        }
        if (order != s.order) {
            if (order == s.previous) ++s.switches; else s.switches = 0;
            s.previous = s.order; s.order = order;
            s.still_since = frame;
        }
        if (!moving_order || !stationary_order || travelled || distance(x, y, target_x, target_y) < 64
            || target_x != s.target_x || target_y != s.target_y) s.still_since = frame;
        s.target_x = target_x; s.target_y = target_y;
        if (moving_order && s.switches >= 8 && frame - s.last_hint >= 1440) {
            recorder().hint(Code::OrderSwitches, frame, owner, id, s.previous, order, s.switches, frame - s.window);
            s.last_hint = frame; s.switches = 0;
        } else if (moving_order && stationary_order && frame - s.still_since >= 720 && frame - s.last_hint >= 1440) {
            recorder().hint(Code::UnitNoProgress, frame, owner, id, order, frame - s.still_since, x, y);
            s.last_hint = frame;
        }
    }
    void script(int64_t frame, uint32_t id, int owner, int file, int town, int pc, int opcode) {
        if (!enabled() || owner < 0 || owner >= 8 || pc < 0) return;
        const uint32_t key = id ^ (uint32_t(owner) * 40503u) ^ (uint32_t(file) * 33u) ^ (uint32_t(town) * 2654435761u);
        auto& s = scripts_[key % scripts_.size()];
        if (s.id != id || s.owner != owner || s.file != file || s.town != town
            || s.pc != pc || frame < s.seen || frame - s.seen > 144) {
            s = {}; s.id = id; s.owner = owner; s.file = file; s.town = town; s.pc = pc;
            s.seen = s.since = frame;
            return;
        }
        s.seen = frame;
        if (frame - s.since >= 3600 && frame - s.last_hint >= 3600) {
            recorder().hint(Code::AiWait, frame, owner, id, pc, opcode, frame - s.since, town);
            s.last_hint = frame;
        }
    }
};
} // namespace native_diagnostics159
#endif
