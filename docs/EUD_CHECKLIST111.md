# Broad EUD and UMS checklist — test111

This cycle continues the exact delivered test110. Original community maps stay unchanged. The checklist describes implemented behavior; final current-source validation is listed in `tests/release_plan111.json` and sealed by `validation/ums-release111.json`.

- [x] Poker Banner command card: show the stock Dark Archon card when global EUD requirements change, retaining Mind Control on the first page.
- [x] Verify real Mind Control casting separately, plus Poker's existing Scarab card exchange, save continuation and replay.
- [x] Package 32 original community maps separately from regression fixtures; exclude 4 unresolved originals and retain each map's actual evidence and settings.
- [x] Correct Capture the Flag's initial deadline to 600 elapsed game seconds, with pause-aware placement and button behavior.
- [x] Add 8 missing mineral/gas cargo types and correct common pickup eligibility, search, order cadence and invalid-terrain drops.
- [x] Add/correct bounded stock AI behavior: exact ownership checks, elapsed-minute branches, research-start waits, deferred thread termination/reclamation and explicit generic-destination patrol.
- [x] Implement raw continued-game trigger results and correct result precedence/yielding, original-participant settlement and continued-player input.
- [x] Add ordinary single-player cinematic Escape/Android Back, authored lock/unlock behavior and recorded playback.
- [x] Add ordinary solo UMS blocking Center View with a deterministic scroll, shared Wait completion, saved state and recorded camera input.
- [x] Keep compatibility settings selectable and explain why 64-bit layout, Korean legacy decoding and Modern timing cannot safely be forced globally.

## Remaining UMS limits

Complete original-engine equivalence is not claimed. The largest remaining area is the original AI region/attack/scouting system. `rush` and `set_attacks` are the only two unhandled instruction values reachable in the inspected stock AI binaries; 16 other absent values can matter to modified scripts. Some existing AI handlers are native adaptations. See [UMS_AI111.md](UMS_AI111.md).

Center View uses deterministic native timing in ordinary non-EUD solo UMS, rather than the original Windows wall clock. Cinematic skipping does not yet operate on the EUD VM trigger list. Full campaign/community-map wins, physical phone input and radio testing remain separate validation work.

## EUD scope retained for later

Keys Movement and Bounce Ball remain skipped as requested. Arbitrary Windows code/DLLs, native callbacks, unbounded client layouts and allocator edits remain outside the agreed target. Test110's bounded API gaps, including `CUnit.cgive`, persistent per-unit button-set overrides and some queued control packets, remain documented in [UMS_TEST_BUILD110.md](UMS_TEST_BUILD110.md); this cycle does not mark them complete.

The 32-map collection is a player download with bounded compatibility evidence, not a promise that every map has been won or that every mode works. The original 132-map testing archive remains historical test material.
