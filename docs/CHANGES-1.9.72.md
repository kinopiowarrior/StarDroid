# StarDroid 1.9.72 • Campaign AI

**Build 253** for the standard Android edition. The package ID and signing certificate match 1.9.71. Install it over the previous version. Keep a copy of your old saves if you plan to downgrade. All players in a LAN or Nearby game should use build 253.

## Changes

- Campaign scripts now select a gathering area separately from their attack target. The AI checks routes for ground and air groups, recruits available units and lets the next wave prepare while the previous one fights.
- An empty opening group can finish gathering. A short-handed group can depart at the script deadline. If no valid enemy exists, the script can continue. Quick attacks use their own earlier deadline.
- Scripted bunker and turret checks now retry after 31 ticks, correcting the one-tick discrepancy in custom scripts. Skirmish keeps its existing AI and timings.
- Save schema 66 accepts earlier saves. Eligible 1.9.71 campaign saves pick up the fix on load. Earlier StarDroid replays retain their recorded rules. The network protocol advances to 253 so peers agree on script timing.

## What changed in Omega

All three enemy scripts previously kept checking an empty opening group from tick 1,808 through the 120,000-step cutoff. They now resume at ticks 1,839 or 1,870. Their first groups with troops departed at ticks 2,711, 3,243 and 4,789 with three, six and six units respectively. Both difficulties produced those first departures. The Normal run recorded four groups before the unattended player lost.

## What the wider scan found

The previous Normal build had 25 attack waits over 3,000 ticks in 16 campaign entries. Eleven were still waiting at the end of a run. These occurred in The Big Push, Egression, The Invasion of Aiur, The Trial of Tassadar, Return to Char, The Insurgent, The Reckoning and Omega. The other long waits cleared before the run ended. The Liberation of Korhal has two affected variants.

| Measurement | 1.9.71 Normal | 1.9.72 Normal | 1.9.72 Hard |
|---|---:|---:|---:|
| Entries run | 64 | 64 | 64 |
| Simulation frames | 4,038,706 | 3,452,698 | 3,323,829 |
| Runs reaching a mission outcome | 39 | 42 | 40 |
| Longest repeated attack check, in ticks | 118,172 | 2,604 | 2,604 |
| Waits over 3,000 ticks | 25 | 0 | 0 |

Every run started without player input and ended at a mission outcome or 120,000 steps. Earlier losses shorten some runs, particularly on Hard. The 3,000-tick screening threshold includes time for a region visit and a script retry after the standard 180 game seconds.

## Other checks

- All 176 route choices, 33 dispatch cases, three scheduled region releases and 40 interpreter conditions agreed with the isolated PC 1.16.1 routines.
- All 19 selected waits in 16 saves made by 1.9.71 advanced in 4 to 86 simulation steps. Saving and reloading mid-gather in Omega produced the same simulation hash 3,200 steps later.
- All 39 Hard Campaign checks passed. All 1,800 simulation checkpoints matched 1.9.71 in 12 skirmishes across four difficulties.
- The signed APK passed v2 and v3 verification, both native architectures and 16 KiB alignment checks.

The tests used the native simulation on a host computer. They cover unattended runs and isolated PC decisions. Full interactive missions, every player choice and physical Android gameplay remain unverified. See [the test guide](../tests/compare253/README.md) and [the results for every mission](../validation/campaign253.json).
