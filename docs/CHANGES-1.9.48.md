# StarDroid 1.9.48 · private normal build 229

This continues [1.9.47](CHANGES-1.9.47.md). Old saves and replays retain their earlier rules. New games use save schema 44. Multiplayer requires matching builds.

| Case | What changed |
|---|---|
| 447 | An SCV, Drone or Probe skipped by the mineral queue while disabled can resume when the final disabling effect ends. |
| 448 | Gas waiters resume at a free Refinery, Extractor or Assimilator. A second worker cannot take over a busy site or remove another worker’s place in line. |
| 449 | The local selection and order voice picker now draws from the same seven random bits as the PC. It stays separate from the game simulation. |
| 450 | Single-response sounds leave the random sequence untouched. |
| 451 | Ultralisk and Torrasque use the PC repeat rule even though their voice ranges run backwards. |
| 452 | Annoyed lines, disabled clicks and building damage sounds leave the last ordinary response in memory. Failed playback still preserves the previous response. |
| 453 | Junk Yard Dog rounds negative travel components down before clipping to the map. It consumes the same two simulation draws as before. |
| 454 | A wandering unit that attacks returns to a fresh wander order without carrying an old destination or pending interruptible move. |
| 455 | Disruption Web and Recall use the PC signed half-span for inverted script locations. An odd width or height can make a one-pixel difference. |
| 456 | Help If In Trouble skips the sentinel region and nonexistent regions when sharing defensive assignments with allies. |

## Checks

The normal regression runner includes the comparisons below when given the caller’s PC 1.16.1 executable, the original data and Python Unicorn. These run actual isolated PC routines and native game logic. Platform sound output, full Windows gameplay and a physical Android screen are outside these checks.

- 13,824 combinations of worker, resource, disable flags, ownership of the gathering slot, order and wait state. PC and native checks both accept the same 36 combinations. Another 126 engine scenarios exercise queue transitions, Restoration, overlaps and compatibility.
- 77,568 selection and command response choices and subsequent random states across the stock voice tables, with controlled starting seeds. Ambient PC activity can give an actual session a different seed.
- 8,192 seeded wander destinations. The old rounding gave 3,731 different results. The corrected coordinates and subsequent random states all match. The PC movement probe stops at the call to pathfinding.
- 162 Web and Recall orders and mutual versus one-way alliance cases. The comparison stops before the spell executes.

The source includes the checks in [retail229.cpp](../tests/retail229.cpp) and [compare229](../tests/compare229/).
