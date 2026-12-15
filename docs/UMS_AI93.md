# Stock AI towns and Zerg defenses, build 93

`patches/native-ums-ai93.patch` adds working stock `creep`, `expand`, and `get_oldpeons` instructions, fixes `try_townpoint`'s expansion-count test, and adds the missing Zerg skirmish defense requests.

The baseline Zerg manager requested workers, army, technology and expansion buildings, but never requested Creep, Sunken or Spore Colonies. The same normal-economy fixture ran for 24,000 frames on build 92 with 30 Drones and no colonies. Build93 requests Sunken/Spore defenses and obtains their prerequisites, builds Creep Colonies using real Drones and resources, then morphs them through the normal production path. Map permissions, creep, requirements, cost and construction time still apply. Placement balances existing Creep, Sunken and Spore totals across bases.

Stock script behavior now includes:

- `creep 4` sets the player's spread-placement policy; other values select compact placement. Creep Colonies and Photon Cannons search from the outer legal placement ring inward in spread mode, and from the town outward in compact mode. Normal creep, psi, map bounds and occupancy checks determine legality.
- `expand number block` finds an unclaimed resource cluster, reserves an existing builder and creates a separate town and child thread at the requested block. The existing resource-distance and reachable-worker planner also supports a transported island builder when transport is available. The parent script continues independently.
- `get_oldpeons quantity` transfers existing main-town workers after the destination depot completes. Worker identities remain assigned during travel and mining; it neither creates workers nor grants resources. Workers temporarily carrying cargo or otherwise busy remain eligible for later transfer.
- Town build requests, building/worker/Overlord counts, build waits, mining and producer selection use the corresponding town. A distant expansion no longer snaps its center to the main depot. Morphed Sunken/Spore Colonies satisfy cumulative town Creep Colony requests. Additional `start_town`/`start_areatown` locations receive their own town context, and `multirun` preserves its parent's town identity.
- `try_townpoint` tests this player's number of extra towns, rather than interpreting its quantity as another player's slot.

The implementation retains the existing main-town objects and bounds extra towns to 16 per player and all threads to 128. Schema 6 saves and multiplayer hashes include extra towns, worker IDs, pending transfers, thread town identity and the player placement policy. Old snapshots default to their existing single-town behavior.

These are deterministic OpenBW manager policies. The primary references establish opcode meanings, controller spread mode, town ownership and worker transfer, but do not specify a complete original placement algorithm. The compact/perimeter search, nearest-town assignment and resource-cluster scoring are therefore implementation choices, not claims of frame-perfect retail AI equivalence. Exact rectangular `start_areatown` building assignment, full original AI strategy, and every script/map branch are not established by this work. Unknown opcodes still stop with an explicit diagnostic.

Primary references:

- [SCAI author/reverse-engineer command guide](https://fraudsclub.com/starcraft/scai/) and [the author's original AI reference](https://pr0nogo.wikidot.com/rs-ai): `creep`, `expand`, `get_oldpeons`, `multirun`, `start_town` and `try_townpoint` meanings.
- [BWAPI Creep.cpp](https://github.com/bwapi/bwapi/blob/main/bwapi/BWScriptEmulator/Creep.cpp): operand 4 sets `CONTROLLER_SPREAD_CREEP`; other values clear it.
- [PyMS AIBIN.py](https://github.com/poiuyqwert/PyMS/blob/master/PyMS/FileFormats/AIBIN.py): opcode numbers and operand layouts. BWAPI's incomplete expansion/worker-transfer emulator is not treated as a complete placement reference.

Run `python3 tests/run_ums_ai93.py --data /path/to/MPQs --engine-dir /path/to/engine --map /path/to/HyhjDjrt-SpecialForces\ Kerri\ World\ 1.scx --map /path/to/7y6htx6D-MP2.scx`. It does not download or bundle maps. The MP2 run keeps all authored human slots occupied by idle peers so its actual AI-start triggers execute.

`validation/ums-ai93.json` records the focused 59 checks and two 24,000-frame actual-map runs, with binary, input and source hashes. The final report compiled the combined build 93 engine from source (`buildSkipped:false`); its source and caller inputs remained unchanged during the recorded runs.

| Check | Observed result |
| --- | --- |
| Same saved terrain, `creep 3` / `creep 4` | Legal colony orders 107px / 288px from the town center; mode preserved by save/restore |
| Zerg/Terran/Protoss scripted expansion | A separate paid depot, local build wait, two transferred existing workers and exact saved continuation; 2352/2280/2376 frames including 240 follow-up frames |
| Normal-economy defenses | Spore completed at 4758 frames; Sunken 7268; existing Bunker 4902; existing Photon Cannon 6372 |
| SpecialForces Kerri World | 24,000 frames, 656 initial / 1038 peak / 1001 final units, 4 AI threads, 6089 owner-7 opcodes, spread mode reached, no AI error |
| MP2, six occupied human slots | 24,000 frames, 446 initial / 586 peak / 531 final units, 7 AI threads; owners 7/8 trained 236/128 units and issued 6/1 attacks; spread mode reached; no AI error |

Both actual-map runs verify their full final snapshot and a frame 240→720 continuation, including the new town and placement data. Neither map reached an expansion town within this bounded run; all-race expansion behavior is established by the separate production-runtime bytecode fixture. These are bounded simulations with idle humans, not full human playthroughs, original-engine differential tests or Android-device tests.
