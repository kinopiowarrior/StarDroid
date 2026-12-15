# StarDroid 1.9.45 · private normal build 226

This build addresses the [48 findings from build 225](StarDroid-1.9.44-follow-up-audit.md) and the additional findings below. The tests distinguish what the game accepts at the cursor from what a unit can actually do in the simulation.

## Changes from #365 through #412

| Cases | What changed |
|---|---|
| 365–370 | Heal checks injury and unit type. Infest checks the Command Center and the 50% cutoff. The Queen can move on a ground click. Fog targeting carries remembered types into Infest, Yamato, Lockdown, Parasite and Broodlings. |
| 371–378 | Repair, Gather, Load and mine placement now validate the clicked object, terrain and seats before confirming. Workers accept their own unfinished gas structures. A remembered gas structure has to match the worker’s race. |
| 379–383 | Patrol, area spells, moving unloads and mine placement retain target information. Explicit Gather uses the visible or remembered harvest order. The simulation handles the latter and keeps the worker and resource checks. |
| 384–394 | Original mission scripts distinguish the nearest Bunker from the nearest eligible transport. Scripts can issue more boarding requests than there are seats. Boarding itself still checks capacity. The exit instruction requests a fresh move and unload at the current position. Vision instructions accept players 9 through 12 and continue. |
| 395–398 | All four results tabs use the PC’s slot-based ordering, human outcome adjustments and computer exceptions. The ranking calculation reproduces signed 32-bit overflow. Display totals keep full precision. |
| 399–408 | An invalid force attack retains its order and gives an error instead of a positive response. Ownership, structure, Stasis, energy pool and target errors have priority over energy costs where applicable. |
| 409–412 | The minimap alternates between the normal dot and a single event color. The timer follows the 200 ms redraw cadence and the 100 ms sweep cadence. Hidden sprites retain the remaining flashes. |

## Additional cases corrected in this build

| # | What changed |
|---|---|
| 413 | A damaged SCV clicking itself sends the ordinary Repair request. The simulation still prevents self-repair. |
| 414 | A Bunker’s Load cursor over terrain or a remembered building sends order 23. |
| 415 | A Bunker sends the entry request for a clicked unit and validates it during execution. It cannot load hostile units. |
| 416 | Loading a burrowed friendly Zergling now gives the PC’s capacity warning. |
| 417 | A sieged vehicle or burrowed Lurker reports a target beyond its stationary range. |
| 418 | A sieged vehicle gives the distinct minimum-range warning. |
| 419 | A cursor left open when its caster is disabled follows the PC’s stale-command checks. Disabled actors gain no new simulation permissions. |
| 420 | A stationary-only group clicking blank terrain with Attack sends Guard. A mobile member restores Attack Move. |
| 421 | A stationary member’s range warning survives when a mobile member can attack the same target. |
| 422 | Installation floor hatches and four door types stay off the minimap, including remembered markers. |
| 423 | The Android minimap cache refreshes single-unit flashes even without an active sweep while the simulation is paused. |
| 424 | Turning off fog preserves the local player’s marker color and completion flash. |

## Checks

The two command sweeps cover 18,166 and 37,740 controlled trials. Their inputs overlap. The first includes every row from the previous 17,950-case audit. The second includes 468 mixed-selection trials. The campaign script comparison covers 35 transport cases and six vision cases. The results tests cover all four tabs. Cases 423 and 424 were found in the Android rendering path. They were checked on the host.

Across all 64 missions, unattended runs reached 1,185,394 frames in total. At 217 save points the test reloaded a fresh map, restored the save and checked 27,993 states. No simulation checksum, outcome, frame or AI clock diverged. These runs stop at an in-game outcome or 21,000 frames. They do not play missions to victory.

Use matching clients for multiplayer. The schema 41 reader retains earlier save and replay rules. Custom EUD cursors bypass the stock target checks. See [build instructions](archive/BUILD-1.9.45.txt), [comparison results](../validation/commands226.json) and [mission results](../validation/campaign-soak226.json). The PC reference ran isolated 1.16.1 routines. The host ran native and Java code with supplied game data. No full Windows client or Android device was used.
