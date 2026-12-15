# StarDroid 1.9.63

Normal Android edition, build 244. This release corrects four behaviors in ordinary gameplay. AI decision logic and custom map scripts are unchanged.

## Player-visible timing

Zerg units could show actions while the birth animation still blocked orders. The command card now stays blank until the birth signal completes the unit. In 31 complete hatches across 12 result types, the card previously changed 15 frames early in 29 cases and 17 frames early in the two Guardian cases.

| Example | 1.9.62 shows actions | PC 1.16.1 and 1.9.63 |
| --- | ---: | ---: |
| Larva to Drone | 319 | 334 |
| Larva to Hydralisk | 439 | 454 |
| Mutalisk to Guardian | 603 | 620 |

Frame numbers start at the first update in each test. The probe checks both the underlying button set and the command builder during birth.

## Simulation state

- An in-place transformation retains the previous speed, velocity and steering values as PC does. This matters during Archon and Dark Archon merges. A moving High Templar 196 pixels from its partner retained speed 853 in fixed-point units at frame 47. Build 243 zeroed it. A stored speed does not imply visible sliding.
- A stationary egg or cocoon no longer receives a fresh movement flag for an unchanged destination. This extends the previous destination handling to ordinary games. Fresh and recycled object slots still start clean.
- When an SCV cannot pay for repair, the failed tick leaves its 16-bit timer at 65,535. A new repair order resets it. Both builds stop without charging for an unpaid repair. The change affects internal state.

## Frame comparisons

The supplied 1.16.1 executable ran its x86 unit and projectile updates under Unicorn. StarDroid ran the C++ engine from each release on Linux. Every sequence ran from a common frame-zero setup. Later frames were generated independently, without feeding native corrections to PC.

| Group | Sequences | Simulation frames | 1.9.62 differing sequences | 1.9.62 differing frames | 1.9.63 differing frames |
| --- | ---: | ---: | ---: | ---: | ---: |
| Zerg morphs and births | 112 | 39,687 | 112 | 32,008 | 0 |
| Templar merges | 54 | 28,544 | 54 | 9,363 | 0 |
| Repairs | 57 | 13,095 | 23 | 4,740 | 0 |
| Other 15 groups | 2,220 | 477,675 | 0 | 0 | 0 |
| Total | 2,443 | 559,001 | 189 | 46,111 | 0 |

A differing frame counts once, regardless of how many units or fields differ. Many sequences exercise variations of the same behavior. Short tests include the start of a morph. Longer ones continue through completion. This is a targeted regression set, so the fraction of failures has no statistical meaning for an arbitrary match.

See tests/compare244/README.md for limits and reproduction. The per-case results are in validation/frames244.tsv. The category totals and command windows are in validation/frame-comparison244.json.

## Compatibility and release checks

The normal Android APK includes ARM64 and x86-64. It uses the same signing certificate as 1.9.62. Package identity, signatures, 16 KiB alignment and native library hashes were verified. Android lint and a physical phone installation were not run.

Engine and StarDroid room and Nearby builds advance to 244. Use the same build on StarDroid peers. Save schema 59 stores the new rules flag. Build 243 saves and tagged replays retain their original simulation rules. The continuation tests checked both builds at frames 300, 450 and 600.

All 31 host regression suites passed. Separate checks included 64 campaign starts, two longer campaign runs, statistics and backup tests, and a software GPU comparison on eight tilesets. Those are separate checks outside the 559,001 PC comparison frames. No live PC opponent, physical network session or full-match replay was tested.
