// The admitted SCR profile preloads the next distinct action frame. Its temporary
// command buffer survives only if that frame runs in the same tick. Reconstruct
// complete commands from the bounded prefetch buffer. The old format
// requires original command boundaries. Build 13515 can also land on a
// different offset in a previous payload, which needs fresh decoding.
#pragma once
namespace native_replay {

static bool might_grow197(const Parsed& p) {
    uint32_t previous = UINT32_MAX;
    size_t used = 0;
    for (size_t block = 0; block < p.actions.size();) {
        auto frame = u32(p.actions.data() + block);
        if (frame != previous) used = 0;
        previous = frame;
        size_t length = p.actions[block + 4];
        used += length;
        if (used >= 512) return true;
        block += 5 + length;
    }
    return false;
}

static void normalize_scr_schedule197(Parsed& p) {
    if (!p.remastered159 || !might_grow197(p)) return;
    struct SourceCommand {size_t source = 0, length = 0;};
    std::array<SourceCommand,512> commands{};
    std::array<size_t,512> sizes{};
    std::array<uint8_t,512> image{};
    decltype(p.actions) result;
    result.reserve(p.actions.size());
    size_t output_block = SIZE_MAX, used = 0, entry = 0;
    uint32_t previous = UINT32_MAX;
    bool grown = false, deferred = false, changed = false;
    auto emit = [&](uint32_t frame, uint8_t player, const uint8_t* source, size_t length) {
        if (output_block == SIZE_MAX || result[output_block + 4] + 1 + length > 255) {
            need(result.size() <= MAX_ACTIONS - 5, "Replay command schedule is too large.");
            output_block = result.size();
            for (unsigned n = 0; n < 4; ++n) result.push_back(uint8_t(frame >> (8*n)));
            result.push_back(0);
        }
        need(result.size() <= MAX_ACTIONS - 1 - length, "Replay command schedule is too large.");
        result[output_block + 4] += uint8_t(1 + length);
        result.push_back(player);
        result.insert(result.end(), source, source + length);
    };
    // Empty frame blocks also advance preload timing. The block observer is
    // separate from the command visitor so a frame with no commands is kept.
    auto block_start = [&](size_t block) {
        uint32_t frame = u32(p.actions.data() + block);
        if (frame != previous) {
            deferred = previous == UINT32_MAX ? frame != 0 : frame > previous + 1;
            previous = frame;
            used = entry = 0;
            grown = false;
            output_block = SIZE_MAX;
        }
        // Block size includes issuer bytes; the copy cursor excludes them.
        if (p.actions[block + 4] + used >= commands.size()) grown = true;
    };
    auto command = [&](size_t begin, size_t end) {
        const size_t length = end - begin - 1;
        if (!grown) {
            // Only command boundaries written by a validated input are eligible.
            std::fill(commands.begin() + used, commands.begin() + used + length, SourceCommand{});
            commands[used] = {begin + 1, length};
            if (p.tournament247) std::copy_n(p.actions.data()+begin+1, length, image.data()+used);
            sizes[entry] = length;
        }
        if (!grown || !deferred) {
            emit(previous, p.actions[begin], p.actions.data() + begin + 1, length);
            used += length;
        } else {
            changed = true;
            const size_t retained = entry < sizes.size() ? sizes[entry] : 0;
            size_t remaining = retained;
            while (remaining != 0) {
                if (p.tournament247 && (used >= commands.size() || !commands[used].length)) {
                    if (used >= image.size()) break;
                    // Only ordinary, bounded in-game actions can be decoded
                    // from a fragment. Never accept engine, menu, save,
                    // chat, pause or extension commands by reinterpretation.
                    auto* data = image.data() + used;
                    const size_t available = std::min(remaining, image.size() - used);
                    // The 13515 replay buffer can contain several commands
                    // inside one retained entry. A complete legacy order with
                    // invalid arguments has no effect, but still takes space.
                    size_t count = 0;
                    bool execute = true;
                    switch (*data) {
                    case 13: count=3; break; // shared vision
                    case 14: count=5; break; // alliance
                    case 20: case 21: {
                        count = data[0] == 20 ? 10 : 11;
                        if (available < count) break;
                        const unsigned type = data[7] | (unsigned(data[8]) << 8);
                        execute = type <= unsigned(bwgame::UnitTypes::None)
                            && data[count-1] <= 1
                            && (data[0] == 20 || data[9] < unsigned(bwgame::Orders::None));
                        break;
                    }
                    case 87: // Recorded player departure, scoped to the replay simulation.
                        count=2;
                        break;
                    case 28: case 42: count=1; break;
                    case 30: case 37: case 38: case 43: case 44:
                        if (available>=2 && data[1]<=1) count=2;
                        break;
                    case 31: case 35:
                        if (available>=3 && data[2]==0 && data[1]<228) count=3;
                        break;
                    case 48:
                        if (available>=2 && data[1]<unsigned(bwgame::TechTypes::None)) count=2;
                        break;
                    }
                    if (!count || count > available) break;
                    if (execute) emit(previous,p.actions[begin],data,count);
                    used += count;
                    remaining -= count;
                    continue;
                }
                need(used < commands.size() && commands[used].length != 0,
                    "Deferred replay command has no independent command boundary.");
                auto saved = commands[used];
                if (saved.length > remaining) break; // Incomplete entries do not run.
                emit(previous, p.actions[begin], p.actions.data() + saved.source, saved.length);
                used += saved.length;
                remaining -= saved.length;
            }
            used += remaining;
        }
        ++entry;
    };
    walk_validated_actions197(p, block_start, command);
    if (!changed) return;
    p.actions.swap(result);
    // Statistics classify represented player inputs, even if the playback buffer discarded one.
    p.recorded_actions198=std::move(result);
    // A retained command now has the issuer from the deferred entry.
    validate_actions(p);
}
}
