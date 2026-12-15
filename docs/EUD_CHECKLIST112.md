# Broad EUD and UMS checklist — test112

Continues the exact delivered test111 source. Final current-source checks are listed in `tests/release_plan112.json`; release and artifact receipts bind the tested code to the APK. The unchanged community map collection retains its prior evidence.

## This cycle

- [x] Add **Original** as the fourth CPU difficulty beside Easy, Normal and Hard. Preserve existing settings values and default Hard. Original chooses the imported original custom-level script for each race and game edition.
- [x] Keep UMS maps in charge of their own AI scripts. Apply the original-script policy to UMS/campaign AI; keep the added skirmish rosters, automatic heroes, upgrades and timed army attacks in Easy/Normal/Hard.
- [x] Handle the remaining AI instruction values, including `rush`, `set_attacks`, static defenses, region predicates, production controls and attack waits. Coverage is an instruction inventory, not proof of complete original-engine equivalence.
- [x] Add persistent attack and region state: grouping, stored attack targets, expansion targeting/repeats, completion/withdrawal, scouting and region-aware AI orders.
- [x] Separate town build goals, global `player_need` goals and the one-shot wanted-unit slot used by `train`/`do_morph`; implement default production, supply timing, unit limits and static-defense requests. Arbitrate spending by priority, retain campaign requests through resource shortages, and support multi-town gas staffing and Archon merges.
- [x] Extend solo UMS Center View and cinematic Escape to live EUD trigger nodes, including node mutation/unlink/current-player cancellation and deterministic recorded input.
- [x] Follow imported maps' Set Next Scenario after solo victory using maps already imported locally, preserving successor information across saves and reporting missing or ambiguous matches.
- [x] Correct Queen infestation accounting: score the original Command Center transformation without physically killing it or suppressing the later Infested Command Center death. Reject non-Zerg Consume targets.
- [x] Save and synchronize new AI/presentation state; validate the selected CPU policy; migrate genuine previous-build snapshots and reject malformed state without changing the running match.

## Interpretation of Original

Original runs the imported game scripts with the restored native AI rules. It is not a renamed Hard mode. It is also not the original Windows executable: pathfinding, action dispatch and manager scheduling remain native implementations. Exact frame-for-frame retail behavior and every full campaign outcome are not established by handler coverage or host regression tests.

The AI implementation details and remaining adaptations are described in `UMS_REQUESTS112.md` and `UMS_REGIONS112.md`. The presentation and scoring contracts have their own112 notes and primary-reference receipts.

## Deliberate behavior and validation boundaries

- Center View uses a deterministic simulation clock. Multiplayer camera projection remains immediate; computer-owned and paused Center View retain their established behavior. The original built-in expansion-campaign cinematic-skip restriction remains.
- Current tests exercise authored scenarios, real engine actions, state migration, replay and lockstep. Full community/campaign winning playthroughs, physical Android input and two-phone radio tests are separate validation work.
- The 32-map community ZIP is unchanged. It is not newly reclassified as a complete112 playthrough matrix. The historical regression map archive remains separate.
- 64-bit wireframes, Korean decoding and Modern timing stay selectable because they can change map-visible layouts, decoding or timing.

## EUD scope retained for later

Keys Movement and Bounce Ball remain skipped as requested. Windows code/DLL execution, arbitrary native callbacks/client layouts and unrestricted allocator edits remain outside the agreed target. The bounded EUD API gaps documented in `UMS_TEST_BUILD110.md`, including `CUnit.cgive`, persistent per-unit button-set overrides and some queued control packets, are not claimed completed by this UMS cycle.
