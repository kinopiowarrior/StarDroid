# Original AI regions and attacks in test112

Test112 adds executable native behavior for all remaining region/attack bytecodes and removes the four related ordinary order exceptions. UMS/campaign games always use this path. The new **Original** melee difficulty uses it with the installed original race script; Easy/Normal/Hard retain their enhanced native managers.

This is a source-informed native implementation, not a claim that the closed-source StarCraft AI has been reproduced frame for frame. Retail bytecode operands and branch predicates are distinguished from the native scheduling choices below.

## Implemented behavior

- `rush`73 selects an enemy, applies all fourteen original count predicates (including strict thresholds, complete-only combat counts, actual incomplete opening buildings, and the Marine/Bunker score cap), consumes its pending force, and branches on a failed target selection.
- `target_expansion`77 now sets a player policy flag instead of changing the town position. `set_attacks`79 supplies the remaining expansion attack budget. A successfully launched expansion attack consumes one budget unit and clears the flag. The next authored `target_expansion` can request another attack.
- Original attacks reserve actual available units, gather at their town, advance together to a retained strategic target, preserve Medics’ healing orders, support existing transport reservations, and release their reservations after the target region is cleared or the force is lost. Stalled forces return to the town. `quick_attack` skips gathering; `wait_finishattack` waits on the actual attack lifecycle.
- `wait_secure` observes threats in owned territory and active defense alerts. `default_min` and `max_force` affect defense strength recruitment. `region_size` sums connected native path-region tiles. `eval_harass` compares planned army strength against nearby enemy strength; `harass_factor` scales the planned force according to the enemy's strength.
- `prep_down` adds the owned force above a reserve with a minimum, preserving the original two Siege Tank mode alias. `if_dif` and `easy_attack` use the AI script's original difficulty field, independently of the application's four setup choices. The app currently supplies original campaign difficulty **Normal (1)** when a town/campaign script starts; this is not a new campaign difficulty selector.
- `capt_expand` refreshes territorial regions. `implode` relinquishes outer regions with at most one controlled neighbor, and subsequent capture refresh restores them.
- StarEdit `make_patrol`/`StPt` issues **AIPatrol (152)**. It supports an active defense/attack region, then explores neighboring regions when unassigned. Explicit map orders also work for human-owned units. The generic command point is still stored for its separate script semantics; AIPatrol does not turn it into a two-point normal Patrol route.
- `AtkMoveEP` uses normal combat acquisition and completes on entering the target region. `HarassMove` follows the native military group's target and handles arrival. `GuardPost` returns registered displaced guards to their home, including unsieging; `ComputerReturn` retains combat/Medic healing while returning a registered guard and relinquishes an unregistered return order.

Region policy, target/staging positions, attack phase/timing, territory flags, scout visits and detector reservations are all saved and synchronized. Schema21 validates region bounds, policy ranges, active attack relationships and duplicate scout reservations. Old saves receive default state and retain original difficulty choices through the separate schema migration.

## Native scheduling choices and limits

The native engine has different path-region geometry and no Blizzard military-AI heap structures. Target selection uses enemy buildings, prioritizing expansion depots when requested. Gathering releases at three quarters assembled or240frames; the stall timeout is180seconds at24frames per second. Exploration picks region priorities and least-recently visited neighbors deterministically. Defensive alerts and production still use the existing native cadence. Those choices are adaptations, not original timing measurements.

HarassMove uses the native attack reservation rather than reproducing every retail leader/follower and withdrawal substate. Guard home behavior is backed by native resource-guard reservations; arbitrary original executable AI pointers are not introduced. All movement and combat run through normal native engine actions, with no Windows executable or DLL execution.

The tests are synthetic native scenarios and deterministic save continuations. They do not establish full campaign playthrough or physical Android parity. Historical test111's two-point Patrol adaptation remains historical evidence; test112 intentionally replaces that expectation with region scouting.

## Primary references

- Caller-supplied original StarCraft1.16.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`, inspected statically only. `tests/inspect_ums_regions112.py` records pinned byte witnesses. Main witnesses: interpreter0045B850; rush0043B0B0; attack targeting0043ABB0; expansion attack0043B9E0/00446BA0; harass evaluation0043B570; harass scaling00447BB0; connected region size00432260; AIPatrol004A1D80 and helpers0043CA30/0043CB00/004384F0; AtkMoveEP00478DE0; HarassMove00478EC0; GuardPost004778E0; ComputerReturn00478490.
- [BWAPI Rush.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Rush.cpp), [Set_Attacks.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Set_Attacks.cpp), [Target_Expansion.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Target_Expansion.cpp), [Prep_Down.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Prep_Down.cpp), [If_Dif.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/If_Dif.cpp): comparison material, checked against the original executable rather than treating emulator stubs as implementations.
- [Teippi ai.h](https://github.com/neivv/teippi/blob/master/src/ai.h) and [ai.cpp](https://github.com/neivv/teippi/blob/master/src/ai.cpp), MIT: structure and region/military ownership reference. No plugin-specific address hooks or Windows machine code are used.
