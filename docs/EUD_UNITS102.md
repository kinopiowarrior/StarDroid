# EUD unit compatibility in test102

This change adds shared native behavior for destructive unit readers and a bounded set of raw status flags. There are no map-name, hash, slot, unit-type, or trigger-address exceptions in production.

## Destructive owner/order readers

The unchanged Sniper Sanctuary II map exposed a missing transition in the test101 read shadow. At CUnit slot 749, address `0x5DA404`, its reader subtracts from the live owner/order DWORD `0x00000307` until the native order is temporarily Die (`0x00000007`). Further subtraction of owner bits must remain in a shadow because an owner transfer would update separate native lists. The map then restores `0x00000307`.

The old dispatcher refused the native pending-Die path once an owner shadow existed. Its final restoration consequently remained in the shadow while the native unit was still scheduled to die. Test102 merges the candidate with the shadow and commits it through the same validated native field writer once the owner is restored. Successful commits remove the shadow. Full-width and masked restoration preserve order, state, and signal bytes.

The unit must still have its world and player memberships and pending-Die state 0. Invalid orders, a nonzero Die state, and writes after native death cleanup cannot resurrect a detached unit. This adds no new save fields or alternate lifecycle.

Diagnostic provenance: `work/units102/trace101-map21.log` captures the first shadow-producing write and intact list memberships, rather than only the final exception.

## Raw status writes

The original 336 Bound map first adds `0x00A00900` to live status `0x00170001` at `0x61B024`, yielding `0x00B70901`; a later authored operation replaces the full word with `0x00A00900`. The original first-write trace is `work/units102/trace101-map24.log`.

Six additional CUnit status bits are writable through the shared adapter:

| Bit | Native interpretation |
| --- | --- |
| `0x00000001` | Completed |
| `0x00000100` | RequiresDetector / BeginInvisibility |
| `0x00000200` | Cloaked / InvisibilityDone |
| `0x00000800` | PassivelyCloaked / FreeInvisibility |
| `0x00040000` | Collision / Unstacking |
| `0x00100000` | Ground collision |

These are raw memory writes. They do not call completion or cloaking commands, alter separate unit/completed counters, create cloak-list memberships, change a cloak counter, or start an image animation. Normal native energy, visibility, detection, movement, and collision consumers see the resulting bits. This distinction is required for authored programs which deliberately edit individual fields independently.

Structural cargo, building/air, burrow, animation, and hallucination edits remain bounded by the existing native contracts. A request that changes an unsupported bit fails atomically. Support for this status subset does not imply unrestricted CUnit memory mutation.

## Detection cleanup

Testing actual native frame consumers exposed an existing high-bit bug: fresh units can retain `0xFFFFFFFF` in their detected-player mask, but target cleanup has only 12 player lists. The original 1.16.1 cleanup at `0x49E8A7` explicitly masks lost-detection flags with `0xFFF` before indexing those lists. Test102 applies the same mask in `update_unit_detected_flags`.

The adapter still preserves an authored raw detected-player DWORD exactly. The mask belongs to the native cleanup consumer, rather than to the memory read/write adapter. Normal detection refresh then stores its calculated native mask.

## Evidence and validation

The uploaded executable was inspected as data and never executed. Its required SHA256 is `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.

`tests/inspect_unit_status102.py` verifies 38 exact static witnesses: 22 retained lifecycle witnesses and 16 additional status/detection witnesses. These include the complete direct invisibility-bit setter at `0x49AFE0`, native energy and visibility consumers, and the 12-player cleanup mask. The static inspection is not a claim of full original-engine equivalence.

Primary source references are pinned to [neivv/teippi commit 05c006c2f74ad11285c39d37135aed03d1fb8806](https://github.com/neivv/teippi/tree/05c006c2f74ad11285c39d37135aed03d1fb8806). Exact source hashes and Git blob IDs for `src/unit.cpp`, `src/unit.h`, and `src/offsets_funcs_1161.h` are recorded in `tests/eud_units102_references.json`. The references establish separate invisibility-list/counter behavior and field meanings; no reference implementation code was copied into production.

The final focused native gate passed 1,288 checks against the frozen source tree, with unchanged source and original-input hashes. It covers:

- Full owner/order readers for all 12 owners, masked restoration, invalid candidates, and post-cleanup rejection.
- Exact raw status values, independent list/census/image memory, real detection/energy/collision consumers, and five high-bit detection masks.
- Immediate save/hash equality and 512 total saved-continuation frames, including 192 frames in the new authored scene.
- 960 total replay frames across two viewpoints, including 480 in the new authored scene, with ordinary multiplayer movement commands after the save checkpoint.
- Retained 240-frame compiled/raw lifecycle equivalence and test101 secondary-order/lifecycle regressions.

The new original CC0 fixture is `eud102-unit-readers.scx`, generated by `tests/create_eud_units102.py`. Its SHA256 is `92c70fa1c250175e62fc5b67e59d624b8f320a9c382109bb95310fa1011a570d`. It runs a real full 32-bit subtract-and-restore reader, a later raw-status edit, and status restoration. It belongs in the separate test-map download.

The final receipt is `validation/eud-units102.json`; its fresh binary and logs are in `work/root102/final/units`. The earlier development receipt remains `work/units102/development.json`. To reproduce the focused gates:

```sh
flock ../../work/compile102-slot3.lock python3 tests/run_eud_units102.py --data ../../work/game-data1161 --output ../../work/units102/final --report validation/eud-units102.json
python3 tests/inspect_unit_status102.py --reference '../../upload/StarCraft(1).exe' --references-dir ../../work/units102/references --output validation/unit-status-reference102.json
```

The runner hashes the complete native source/header and codec graph, all included test helpers, the binary, and the original archives. Reusing a binary requires the exact matching source receipt. The static gate currently passes all 38 witnesses. No physical Android test is implied.

## Original-map boundaries

Development probes against unchanged archives show 336 Bound reaches 240 simulated frames with 48 live units after setup. Sniper Sanctuary II passes its former frame 2 reader blocker and reaches frame 10, then stops at unsupported write `0x0059CC78`, trigger `0x104584A0`, player 1. This address is 48 bytes before the classic CUnit array beginning at `0x0059CCA8`; it must not be admitted as a CUnit field or anonymous storage without identifying the authored pointer calculation and real native meaning.

Logs: `work/units102/probe102-bound336.log` and `work/units102/probe102-sniper.log`. These development probes establish progress, not completed gameplay. The final original-map corpus report owns longer runs, inputs, save/replay checks, and each map's current limitation.
