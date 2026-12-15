# StarDroid 1.9.50 · private normal build 231

This continues [1.9.49](CHANGES-1.9.49.md). New saves use schema 46. Earlier saves and replays keep their previous simulation rules. Use matching versions in multiplayer.

| Case | What changed |
|---|---|
| 466 | Computer-controlled passengers return to computer orders after unloading from a transport or Bunker. Human passengers keep their ordinary idle order. |
| 467 | A computer transport begins moving toward the destination before trying an early drop. |
| 468 | Early drop checks now place each hidden passenger at the ship for the same landing check used during unloading. A worker blocks the entire attempt before that step. A Reaver blocks its own check beyond 512 pixels. |
| 469 | Irradiate uses the source unit’s loaded state for its distance check. The difference matters when cargo flags and slot membership disagree. |
| 470 | Irradiate visits the live passenger slots within the carrier’s current capacity. It skips stale IDs, missing sprites and completed death states. |
| 471 | A direct combat death inside a transport, Bunker or resource building now counts in the mission’s Deaths condition. Scripted removal still follows its own rules. |
| 472 | Destroying a transport after a passenger has already received a lethal hit no longer adds a second kill for that passenger. |
| 473 | Give Units transfers the current cargo range when custom data changes capacity. |
| 474 | Bunker attack priority uses the first valid passenger within that same range. |
| 475 | Checking free space after a capacity change no longer wraps a negative count to a large positive number. |
| 476 | Invalid oversized or zero-space cargo setups cannot write past the eight physical slots. Unloading clears the original slot even after capacity shrinks. This is a safety measure for edited data. |

## Verification

The [engine fixtures](../tests/retail231.cpp) ran 13,658 checks. The [isolated PC comparison](../tests/compare231/cargo.py) covered the following cases.

- 12,768 Irradiate eligibility checks across all 228 types. The previous rules differed on 216 deliberately mixed statuses. Normal matching load flags were unchanged.
- 432 first-passenger decisions, 3,888 boarding space checks and 48 transport destruction cases with live, dying, dead, absent and recycled slots.
- 64 landing orders, including 28 computer orders that previously differed. Bunker, Reaver, cooldown and worker handling were included.
- 16 early drop sequences and 40 combat score cases. Placement and order delivery were intercepted at the PC routine boundaries. Actual map placement and the combined lethal Irradiate and transport scenario ran in the native engine.

The comparison used a supplied PC executable and caller-owned data. The package contains the tests without those files.
