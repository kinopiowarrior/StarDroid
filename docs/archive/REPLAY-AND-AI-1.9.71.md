# StarDroid 1.9.71 | Replay fixes and campaign AI

**Both replay discrepancies are resolved in the local SC4J-SCR comparison tool.** The Android spell code already produced the PC result in the tested cases. There is no APK change. Campaign and skirmish AI are unchanged.

## What changed

A projectile could lose its target after that unit moved. The simulator kept the original aim point. The patch records the last sprite position just before the unit reference is cleared. Point casts and missing sprites keep their stored positions. The patch has no spell, map or replay identifiers.

The old replay metadata also disabled the terrain adapter for these two recordings. With the supplied Classic data this caused movement to differ as early as frames 580 and 187. Enabling the project's hash-checked terrain adapter reproduced the two archived simulator traces exactly. That isolated the later spell differences. The new runner keeps those historical traces as regression checks.

| Test | First difference before the projectile fix | Correct PC outcome |
|---|---|---|
| Disruption Web, CWAL 188 | Frame 30,128 | Both fields appeared at (1140, 504). The original aim was (1117, 504). |
| Plague, CWAL 305 | Random state at 31,807 and orders at 31,808 | The center moved from (1229, 1504) to (1224, 1507). Two more Zerglings were hit and one Marine was spared. |

The two corrected recordings matched StarDroid for all **144,611 gameplay frames**. Four more recordings on Attitude SE 2.1 raised the total to **240,272**. All six matched at setup and on every frame in both recorded streams. The streams cover checksums, random state, resources, unit identity, health, orders, movement and pathing. Six isolated trials ran the 1.16.1 spell routines, including stationary targets that reproduced the original aim points.

The full recordings were compared with the simulator. The Windows executable was used for controlled decisions and effects only. This run does not establish complete game parity, cover every replay in the previous archive or test a physical Android device.

## Campaign AI

**Omega has a reproducible attack staging problem.** At AI tick 1,808, three enemy scripts check an empty attack group before assembling a new wave. The original PC routine selected a staging region in each case. StarDroid left the region unassigned. Both initially waited. The difference is the state left behind for the AI manager to process.

| Script | PC region with deterministic selection | StarDroid region | StarDroid checks through frame 60,000 |
|---|---:|---|---:|
| ZB0A | 344 | None | 1,878 |
| ZB0C | 238 | None | 1,878 |
| ZB0E | 322 | None | 1,878 |

The PC probe used the map and unit state captured immediately before the instruction. All three enemies also received regions with each of four alternate seeds. Marking every player allied made all three PC checks advance immediately. StarDroid retried after 31 ticks in the separate no-enemy test.

In the normal run, all three scripts were still on that instruction at frame 60,000, and their attack counters were zero. A diagnostic run let these empty groups proceed. Its counters reached 13 by the time the unattended game ended at frame 19,532. These counters measure attack starts. They cannot tell us how many attacks reached the player. Other units can still fight or defend. The experiment is isolated from the game. Skipping every empty group would miss the PC staging step.

**Next priority** is the campaign attack manager. Separate finding a staging region from sending units, then check when the PC manager releases the wait. The exact PC launch time and later waves have not been established.

### Other findings

- The Trial of Tassadar, Return to Char and The Reckoning also had long waits. These groups had requested units and an assigned region. They are open questions. The empty-group experiment had no effect on them.
- In controlled tests, the bunker and turret waits retried after 30 ticks on StarDroid and 31 on PC. Neither wait was reachable in the 293 stock script entries checked. These are potential custom-script differences.
- There is no recommendation here to change improved skirmish behavior. Hard Campaign was off throughout. Skirmish was outside the audit.

### Coverage

All 64 entries in missions.json started and ran without an interpreter error. They include the tutorial and alternate mission entries. Fifty reached 18,000 frames. Fourteen ended earlier through game outcomes. Across 1,058,441 frames the interpreter ran 134 script IDs and 55 different instructions in 55 entries. Nine entries had no observed AI script dispatch during the opening. Seven entries received longer baseline and experimental runs. No player input or cheats were used.

The 40 paired interpreter cases yielded 35 matches and five mismatching inputs across three instructions. Four of those differences were repeated flag combinations for the two unused waits. The Omega region checks are separate. Full Windows mission playthroughs remain untested.

[Reproduction steps, patch and evidence](../../tests/compare252_followup/README.md) are included with the source. Original source ZIP SHA-256 is 927641e0539af04157cc45e8e338fd28c4f288669379d06eba330e4cd0e03f10.
