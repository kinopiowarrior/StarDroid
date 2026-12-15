# StarDroid 1.9.49 · private normal build 230

This continues [1.9.48](CHANGES-1.9.48.md). Earlier saves and replays use their prior rules. The new save schema is 45. Multiplayer requires matching builds.

| Case | What changed |
|---|---|
| 457 | A rescue checks the original 128-pixel square. The right and bottom edges no longer trigger up to two pixels early. |
| 458 | Ally and Enemy scripts change relations only for owners picked by the PC location search. |
| 459 | A narrow Junk Yard Dog location no longer issues wandering orders to units merely enclosing it. |
| 460 | Make Patrol uses the same location search to pick units. |
| 461 | Set Generic Target resolves an inverted patrol rectangle with the original signed half-width and half-height. |
| 462 | Enter Bunker and Enter Transport now use the location’s own edges when selecting passengers. The carrier search still follows the rules from 1.9.47. |
| 463 | Exit Transport uses the same location boundaries for carriers, including empty carriers. |
| 464 | An Exit Transport order follows the carrier until the first unload update. A moving ship no longer heads back to an old point before unloading. |
| 465 | The area checks for EMP, Irradiate, Ensnare, Plague, Stasis Field, Maelstrom and Acid Spores handle empty vertical index ranges like the PC. This matters for unusually tall footprints and edited data. |

## Checks

Two different search routines run in the PC game. The original location search uses the edges in its rectangle directly. The expanded search widens small areas so it can find enclosing units. Effects and scripts now call the appropriate search. Normal splash and trigger searches retain their existing behavior.

The PC comparison tested 60,192 rectangles for each routine using the dimensions of all 228 stock unit types. A second group of cases placed an unrelated unit at the same height but far to the right. This exercises the vertical index even when the other unit is outside the location. The earlier direct search differed 3,223 times. Scripts using expanded searches instead of direct ones differed 16,583 times on the same inputs. All 120,384 final comparisons matched. These counts measure deliberately chosen boundary cases, not the frequency of errors in live missions.

The checks also cover 32 carrier handoffs, 8 script and patrol cases, and 16 rescue edges. See [the native scenarios](../tests/retail230.cpp) and [the isolated PC comparison](../tests/compare230/area.py). The normal regression runner runs both with the caller’s PC executable, data and Unicorn installed.
