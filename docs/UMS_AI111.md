# Ordinary UMS AI additions in test111

This change adds four interpreted AI instructions, fixes four existing instruction semantics, and reclaims completed threads. It is bounded native AI support, not complete parity with StarCraft's original region, attack, town and scouting managers.

## Added and corrected behavior

- `if_owned` (106) and `notowns_jump` (1) use actual player unit counts. Paid production queues are not owned units, ownership is per player, and an evolved Hive does not satisfy an exact Hatchery query. Counts change through the engine's normal birth/death bookkeeping.
- `time_jump` (49) compares its unsigned byte argument in **elapsed scenario minutes**. The old implementation compared against an AI-frame multiple. It now shares ordinary UMS elapsed time, including scenario pauses.
- `wait_upgrades` (71) waits until that player's requested upgrades **and technologies** have started or completed, considering all of its towns. An upgrade already in progress contributes one level. Campaign policy activates the wait; an ordinary noncampaign controller does not block on it. Retry is 30 AI frames. This uses native request lists; it does not reproduce every detail of retail town-manager request scheduling.
- `killable` (98) persists a thread's killability. `kill_thread` (97) marks killable threads across all players. A sleeping marked thread is removed when it next wakes. A marked caller continues its current interpreter run until it yields. New `multirun` or expansion threads start unmarked.
- Completed threads are reclaimed each AI tick. Repeated `multirun` no longer consumes the 128-thread limit with already-finished children.
- `set_gencmd` (80) records a per-player generic destination. `make_patrol` (81) issues a real native patrol to eligible owned movable units. Stock StarEdit `StTg`/`StPt` retain the complete authored location rectangle; numeric instructions use the existing native town-anchor/radius convention.

### Patrol adaptation boundary

The explicit `StPt` operation implements the documented StarEdit patrol intent using the native **Patrol** order. It moves outward and returns, supports combat through the existing patrol implementation, and continues across save/restore.

This is intentionally documented as an adaptation. Retail `make_patrol` at `0x0043C330` issues **AIPatrol (152)**; that order's handler at `0x004A1D80` uses the original AI region defense/scouting manager rather than the native normal-patrol state machine. Complete retail region behavior is not implemented. Automatic AIPatrol defaults, including otherwise-unassigned computer flyers, are unchanged.

## Persistence and checks

Schema20 stores the three-valued thread kill state and eight generic destination points. Schema1–19 migration initializes unmarked threads and zero generic destinations. Snapshot restore publishes these fields, and network synchronization hashes include them. Parent release validation also exercises a genuine test110/schema19 snapshot.

`tests/native_ums_ai111.cpp` runs real imported game data and native simulation. It covers paid production versus owned units, ownership/morph/death distinctions, elapsed-minute boundaries, paused time, research-start waits, global/self thread termination, new child state, 400 repeated multirun cycles, corruption rejection, save/hash continuation, exact StarEdit source selection, and actual outbound/return patrol motion.

The relevant receipts are:

- `validation/ums-ai111.json`: native behavioral regression.
- `validation/ums-ai-reference111.json`: pinned executable static witnesses; this does not execute or distribute the original executable.
- `validation/stock-ai-audit111.json`: conservative reachability audit of all 293 nonempty imported stock script entries. It follows both sides of conditional branches, calls, spawned threads and expansion blocks. Decoding coverage is not a map-playthrough or behavioral-parity claim.

Reproduce after preparing the engine and supplying the original caller archives:

```sh
python3 tests/run_ums_ai111.py --data ../game-data1161 --compile-lock ../private/native-compile.lock
python3 tests/inspect_ums_ai111.py --exe '../private/recovered-inputs/StarCraft(1).exe' --output validation/ums-ai-reference111.json
python3 tests/audit_stock_ai111.py --scripts ../reference-ai
```

The last command expects caller-extracted `aiscript.bin` and `bwscript.bin`, not bundled game data. These are obtained with `tests/native_mission_extract.cpp` from `scripts/aiscript.bin` in `patch_rt.mpq` and `scripts/bwscript.bin` in `BrooDat.mpq` for the inspected 1.16.1 inputs.

## Remaining AI limits

The interpreter now has handlers for 95 of the 113 valid original bytecode values. Several older handlers remain native approximations; this number must not be described as 95 fully compatible instructions.

Of the 18 values without handlers, only two are reachable in the inspected stock scripts:

| Instruction | Stock entries | Remaining dependency |
| --- | --- | --- |
| `rush` (73) | PMCu, PMCx, TMCu, ZMCu | Original attack-region targeting and its enemy-count predicates |
| `set_attacks` (79) | PMCu, TMCu, ZMCu | Repeat expansion attacks and the original attack-state lifecycle |

The other 16 absent handlers are not reachable in these stock binaries: `wait_secure`, `build_bunkers`, `wait_bunkers`, `fatal_error`, `build_turrets`, `wait_turrets`, `default_build`, `harass_factor`, `region_size`, `eval_harass`, `prep_down`, `implode`, `if_dif`, `easy_attack`, `wait_finishattack`, and `quick_attack`. Their absence can still matter to modified EUD AI bytecode. No parser-only/no-op support was added for them.

Existing larger differences include default building policy, detailed attack grouping and timeouts, full region/scouting behavior, training request lifetime, and some defensive/expansion manager behavior. Full ordinary UMS or campaign playthrough coverage is not established by these focused tests.

## Reference trail

The static witness executable is identified only by SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`; it and the caller MPQs are excluded from distribution.

- [BWAPI ScriptThread.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/ScriptThread.cpp), blob `6aff74eb76dffbd2c357e930ab4e739cd657ad24`, and [ScriptThread.h](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/ScriptThread.h), blob `433228fd16d70245a076bd6f517cd96b4d3a4b3c`: killability/thread lifecycle comparison.
- [BWAPI Time_Jump.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Time_Jump.cpp), blob `7cf15d26e197124d7ce4892cfd7789b9e5b54da2`: minute comparison. Retail `0x0045BB18` multiplies by60 and compares elapsed seconds at `0x0058D6F8`.
- [BWAPI Wait_Upgrades.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Wait_Upgrades.cpp), blob `48ec64ae866e1bb05e4ecabb6566e0cf577a0262`: instruction meaning comparison. Retail request manager `0x0043651C` through `0x004365CC` confirms technology requests also clear the campaign research-ready flag.
- [BWAPI Kill_Thread.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Kill_Thread.cpp), blob `c3d09a47ee2039a10c02ea721bab4df96f9aceab`, and [Killable.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Killable.cpp), blob `02c01ef8d8a0a5df397e26a0eb16ac7a0e8f9c79`. Retail `0x0045C2E3` iterates the global list; `0x0045CBF5` checks pending termination after sleep.
- [BWAPI Set_Gencmd.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Set_Gencmd.cpp), blob `e5843c191fd58734fe19e9b33106fa2019db3453`: stored generic destination.
- [GPTP orders_root.cpp](https://github.com/BoomerangAide/GPTP/blob/master/GPTP/hooks/orders/0_orders/orders_root.cpp), blob `fbd7f9271e5544ba151ce3fd323543eeba52601a`: original AIPatrol handler address. Retail `0x0043C3A6` and `0x0043C3AF` establish owner and movable selection filters.
- [SCAI command guide](https://www.fraudsclub.com/starcraft/scai/): documented StarEdit generic-destination/patrol intent. The guide is supplementary; executable witnesses take precedence when they differ, notably research waits and AIPatrol's region-manager dependency.
