# StarDroid 1.9.51 · private normal build 232

This continues [1.9.50](CHANGES-1.9.50.md). New saves use schema 47. Earlier saves and replays keep the original rules for their version. Multiplayer requires matching versions.

| Case | What changed |
|---|---|
| 477 | An AI attack-move that needs an island crossing can now request a transport. |
| 478 | Moving to a unit and following a unit use the same pickup decision. The destination for the flight is captured while the interrupted order keeps its unit target. |
| 479 | An eligible Reaver requests a Shuttle even on connected land at 960 pixels or farther. Military region states 1 and 2 suppress this shortcut. Warbringer retains its own behavior. |
| 480 | Ground troops can wait when a qualifying transport is busy. The computer no longer immediately gives up because the ship is unloading or already collecting someone else. |
| 481 | With several eligible ships, the PC compares the passenger’s fixed-point coordinates against each transport’s sprite position. StarDroid now uses that same calculation and preserves the first match on ties. |
| 482 | The unit keeps its interrupted order ahead of existing queued commands. A Goliath or Tank turret goes idle for the crossing. Both parts are marked ready to attack. |
| 483 | An SCV repairing a flying building skips a pickup request. A separate guard excludes aircraft, turret subunits and invalid landing terrain. |
| 484 | A neutral passenger whose pickup ends uses its idle order. After assignment, the pickup approach also checks the unit’s movement regions. |

## Checks

The [native tests](../tests/retail232.cpp) exercise two stock maps, including the island crossing on The Battle of Braxis. The [PC fixture](../tests/compare232/transport.py) compares transport selection and order insertion. It supplies terrain lookup results from the native fixture and captures the outgoing queue commands. These checks do not independently validate the PC map parser or the entire AI.

The original choices differed on 2,808 of 23,328 controlled two-ship cases. After the change all 23,328 matched. All 9,408 routing decisions also matched, including 4,608 positive requests. Tests cover prior saved rules, humans, active and busy aircraft, damaged transports, preserved queue entries, turret behavior and the 959, 960 and 961 pixel thresholds.

The extended campaign test accepts an optional --hard argument. It verifies saved difficulty and cargo links alongside the existing post-load simulation checks.
