# Optional recovery of unsupported EUD operations (test109)

The EUD options popup adds **Continue after EUD errors**, off by default. It skips selected unsupported operations, which can break authored map logic. It does not make a map fully compatible or suppress every error. The normal error path remains the default. The diagnostics panel displays whether recovery is enabled and the number of operations skipped.

## Exact boundary

Recovery is limited to the synchronized EUD trigger interpreter. The recovery unit is one decoded condition or one decoded action; completed earlier actions remain completed. No whole-trigger rollback is implied.

| Kind | Unsupported operation | Recovery |
| --- | --- | --- |
| 1 | Condition opcode above 23 | Condition false; remaining conditions/actions in this trigger are not executed |
| 2 | Action opcode above 59 | Skip that action |
| 3 | Ordinary condition requires an invalid current-player context | Condition false |
| 4 | Ordinary action requires an invalid current-player context | Skip that action before dispatch |
| 5 | Terminal unsupported DWORD read during EUD memory condition | Condition false |
| 6 | Terminal unsupported DWORD read in one Add/Subtract EUD SetDeaths operation | Skip before any write |
| 7 | Terminal unsupported DWORD write in one EUD SetDeaths operation | Skip the uncommitted write |

Kinds 5–7 use a distinct exception type thrown only at the terminal unsupported-memory fallback. The interpreter catches it only around `eud95_condition` and one `eud95_action`. Direct APIs, UI/observer queries, byte-copy loops, trigger decoding and native trigger actions do not get a recovery boundary. Terminal writer fallbacks and their typed setters were reviewed for canonical mutation before rejection; packed DWORD setters prevalidate every touched field before committing any field.

Structural errors still stop: invalid/unaligned trigger links, decode failures, trigger execution budgets, allocations, partially applied multi-byte operations, generic native exceptions, malformed command queues, incomplete destructive-read shadows, invalid replacement pools, malformed graphics, and other deferred end-of-pass validators. Crash/disconnect handling is unchanged. There is no blanket exception swallowing, arbitrary Windows code emulation, or promise of recoverability after memory corruption.

## Session and persistence contract

`eud_state95::options109` uses bit0 for recovery and bit1 for the separate expanded wireframe resource layout. Valid values are 0–3; default0. Timing remains an independent field. Options cannot be written by the map. Solo setup or the room host may select them before a new match. Room guests and saved-room resumes cannot change them. The per-map preference seeds new setup only.

Java `MatchSetup.eudOptions109` uses JSON key `eudOptions`. Absent legacy metadata means0; fractional, nonnumeric, negative, unknown-mask and non-UMS settings are rejected. The setting propagates through host setup, JNI `configuredInit`, native setup and replay setup. Saved metadata must match the authoritative native restored option value before play resumes.

Schema19 appends four uint32 recovery values to the EUD state: `options109`, `recovered109`, `last_recovery_kind109`, `last_recovery_address109`. Schema1–18 restoration defaults all four to0. A fifth DWORD, `repulse_layout109`, preserves the independent allocation ABI described in `EUD_REPULSE109.md`. The count saturates at `0x7fffffff`; it cannot wrap. Kind0/address0 are required when count0. Nonzero diagnostics require recovery enabled and an initialized EUD VM. Nonzero options require UMS. All four values enter the synchronized hash. Diagnostic state is constant size; no unbounded error log is retained.

Test109 replays include the options DWORD after timing/profile rate in the existing app footer, followed by the internal repulsion-layout DWORD. The app engine tag changes to109 as part of release integration. No new independent replay format is introduced. Old untagged classic replays retain default0; tagged older-engine app replays are rejected by the existing version gate. Replay begins with zero recovery diagnostics and reproduces them by executing recorded triggers; player and observer views do not change counts.

## Verification

Run `python3 tests/run_eud_recovery109.py --data /path/to/game-data --compile-lock /path/to/compile109.lock` against the integrated109 tree. The isolated implementation uses `--expected-engine 108` until the release owner integrates ENGINE109. The runner records the complete native source closure, original fixture/data hashes, binary receipt, log and actual tested engine. Existing tests and original community maps are not altered.

Original CC0 fixtures exercise all seven recovery categories and working actions/triggers after failures, strict-default failure, failed-condition action suppression, Add/Subtract read failures, rejected packed DWORD atomicity, and fatal pointer/decode/budget/read-shadow/graphics errors. Save continuation and replay are compared frame-by-frame across both timing profiles, solo/network, player/observer viewpoints, and recovery with either wireframe option bit. Separate109 migration, protocol, popup and real-map suites cover their respective boundaries. Passing recovery tests means the documented mechanism works; it is not a full-map playthrough claim.
