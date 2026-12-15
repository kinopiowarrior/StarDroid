# Keys Movement: path boundary investigation, test106

Keys Movement's obstructed six-human D-then-W sequence remains an explicit compatibility boundary. This investigation adds a more precise causal trace and checks the relevant classic instructions. It does not change collision geometry, trigger selection, the original map or production engine behavior.

The exact original archive is `rB64dT6R-EUD Keys Movement 003.scx`, SHA-256 `682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813`. The diagnostic preserves its six authored human slots and computer slots. P1 sends ordinary framed D down/up at loop iterations 120/152 and W down/up at 320/352. The report records actual native frame numbers separately.

The observed sequence is:

1. The civilian moves right from `(176, 320)` to `(224, 320)`. The map subsequently requests `(272, 320)`, which overlaps the idle P2 civilian at `(256, 320)`.
2. Native path construction changes the movement destination to `(239, 320)` while the mover is still at `(224, 320)`. This happens before it could collide physically with the idle peer. The mover later reaches `(239, 320)`. No collision-recovery movement state is entered during that sequence.
3. At `(239, 320)`, a fresh read-only path query for `(272, 320)` selects the idle peer, computes expanded blocker bounds `(239, 300)..(273, 340)`, and returns the source itself as a completed destination. Directional collision queries identify a blocker for one pixel right, but none for one pixel up, left or down. The test compares the serialized world before and after these queries.
4. Actual W input reaches the original triggers, but their mobile grid selects the center `(239, 320)`. The original civilian does not move upward. The retained investigation describes the grid ordering and aligned branch controls in [test104](EUD_KEYS_INVESTIGATION104.md).
5. A read-only upward path query from `(239, 320)` retains the requested `(239, 272)` endpoint and succeeds without a blocker. This establishes a path result, not actual movement.
6. A separate ordinary select-and-Move command targets `(239, 272)` and is accepted. Original trigger 5 unconditionally orders current-player civilians from Anywhere to location 1 on each trigger pass, then preserves itself. It restores the center target `(239, 320)` before the unit moves. The diagnostic explicitly requires accepted-then-overridden behavior and no upward displacement, and checks its saved continuation and recorded replay. It never substitutes this command for the failing authored W branch.

The new `tests/native_keys_trace106.cpp` diagnostic also retains the solo D/W/A/S and unobstructed multiplayer A/W/D/S controls under both Classic and Modern timing. Passing those controls does not admit the obstructed multiplayer case. `validation/keys-trace106.json` must retain `mapCompatibilityPassed:false`.

## Classic instruction evidence

The caller-owned classic 1.16.1 executable has SHA-256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. `tests/inspect_keys_reference106.py` verifies twelve pinned instruction spans, including the four retained placement/search witnesses. No executable bytes or game data are distributed.

| Classic span | Observed operation | Native counterpart |
| --- | --- | --- |
| `0x42F152..0x42F1F0` | Expand each target-blocker edge by the opposite mover extent plus one pixel. | `pathfinder_find_next_short_path` target bounds |
| `0x42F1F1..0x42F280` | A source on that boundary becomes a one-point completed path, without a stuck flag. | Same function's boundary-goal branch |
| `0x430BE0..0x430D16` | Destination blocker query uses expanded extents and inclusive comparisons. | Destination candidate query and inclusive `is_intersecting` |
| `0x4304D0..0x430894` | Movement collision includes the entering edge and destination-edge equality. | `check_unit_movement_unit_collision` |
| `0x4F20D0..0x4F2155` | Apply collision-candidate interaction and unit-state filters. | Same native collision consumer |
| `0x42DA00..0x42DA8F` | Point blocking uses expanded extents and inclusive containment. | Inner bounding-box intersection at movement/path consumers |
| `0x42FC10..0x42FDFD` and `0x42FE00..0x42FE86` | Consume the path result and adjusted movement destination. | `path_progress` and its callers |

The pinned [Teippi function offsets](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets_funcs_1161.h) identify `MakePath`, `FindCollidingUnit` and `DoesBlockPoint`. Its author's [movement-collision implementation](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unitsearch.cpp) independently documents the unusual entering-edge inclusion. These references corroborate the specific consumers; they do not prove the whole pathfinder or map matches retail.

The ±1 target expansion gives the same x=239 edge observed natively. Changing it to x=240, removing collision-edge equality, sorting the map's grid differently or snapping its unit to a grid would contradict the inspected consumer contracts or bypass the original triggers. No such workaround is included.

## Reproduction and remaining evidence

From the project root, with caller-supplied assets:

```sh
python3 tests/inspect_keys_reference106.py --exe /path/to/StarCraft.exe --output validation/keys-reference106.json
python3 tests/run_keys_trace106.py --data /path/to/1161-mpqs --map '/path/to/rB64dT6R-EUD Keys Movement 003.scx' --compile-lock /path/to/compile106.lock
```

The runner rebuilds the native diagnostic, binds the full C/C++ source inventory, input assets and executable, and checks both timing profiles. The reference inspector verifies static instructions only. Neither tool executes the retail client.

A defensible production change still requires a concrete classic divergence, such as an original-client trace of this exact roster and D/W input schedule showing a different blocker, accepted path, resting coordinate or grid target. The present evidence narrows the outstanding question and demonstrates that a native upward path query succeeds while the original Always Order overrides an ordinary upward command; it does not establish that the map itself is defective or that its original multiplayer behavior has been fixed.
