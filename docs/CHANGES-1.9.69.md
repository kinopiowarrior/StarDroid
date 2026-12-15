# StarDroid 1.9.69 · Build 250

Normal Android build for ARM64 and x86-64. The native recording, room and Nearby build numbers advance to 250. Save schema 64 is unchanged. Use the same build on the StarDroid peers.

## Fixes

- **Canceled Refinery site.** The temporary site in an expanded replay reports the empty type, 228, instead of borrowing unused type 158. The marker has its own record. It is excluded from strength, training and unit counts. The 228 real entries remain numbered 0 through 227. In Fighting Spirit 1.4, r3f5d3ad4a, the site exists at 6,004 only, and the geyser remains. Restoring a checkpoint on the affected frame preserved all 180 subsequent frame fingerprints.
- **Disabled vehicles.** The attached actor retains its command-card ID when Lockdown or Stasis disables the parent. Both remain disabled. This changes the unit record without exposing another command panel. The earlier build disagreed on 24 of 40 full cast sequences. Both normal and hero variants were affected. All 40 now pass through recovery. Separately, 32 cases covering the end of a pre-existing effect now pass with the corrected initial record.
- **One-step routes.** On a fresh path, requesting a single entry from an empty circular vector could allocate capacity without adding the entry. The path builder now explicitly inserts it while retaining the first entry on reuse. A sharp turn checks bounds before reading the current region, including after loading an old empty list. Six Spawn Broodlings cases previously exposed a retained-count mismatch. All 57 now agree on the count. Recycled region values remain separately measurable.

## Correction to the 1.9.68 report

The 105 siege-tank disagreements were sensitive to the startup state of the PC test. The isolated PC search started with a zero query counter. An earlier search could leave a unit marked with the number a later search was about to use. In the SCV case, the third rectangle search could consequently skip the tank. A normal PC search before tick one removed the split, without changing StarDroid pathfinding.

| Prior PC searches | Trials | Gameplay differences | HP differences | Random-state differences |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 105 | 105 | 40 | 39 |
| 1 | 105 | 0 | 0 | 0 |
| 4 | 105 | 0 | 0 | 0 |
| 16 | 105 | 0 | 0 | 0 |
| 64 | 105 | 0 | 0 | 0 |

Native raw actor and path hashes are identical across these controls. The original positions split in 47 cases. At tick 147 the uninitialized SCV comparison produces 130 versus 142 tank HP. The initialized comparison produces 130 on both. Nineteen of those 105 still have primary-image bookkeeping differences. Four searches are used in the main analysis. All 10,092 unaffected cases kept their original projected hashes. This establishes sensitivity to setup. It does not rule out every corner case during a real Windows startup.

There are 92 command-driven cases and 13 preset cases. The earlier report grouped five commands with the preset orders. Delaying commands to frame 2, 5 or 9 leaves 67 disagreements per group of 105 with the empty PC history, including 21 HP differences. With initialized history all three groups agree on gameplay. On the larger terrain, the test also now selects only the parent vehicles when attached turrets are observed.

## Coverage

| Controlled comparison | Sequences | Frames |
| --- | ---: | ---: |
| Previous inventory | 10,197 | 1,860,645 |
| Approaches, duels, obstructions, movement, gathering | 4,122 | 1,021,908 |
| Status effects, combinations and expiry | 1,060 | 135,680 |
| Lockdown and Stasis through recovery | 40 | 47,040 |
| Fighting Spirit terrain and course changes | 432 | 217,728 |
| Clustered spell targets | 939 | 422,637 |
| Total | 16,790 | 3,705,638 |

Across 14,934,592 tracked actor updates, the measured gameplay fields, live image properties and waypoint coordinates agree. There are 14,220 cases with no recorded differences at all. The other 2,570 have the internal differences below. This is a targeted test mix. The counts do not estimate how often a player will encounter a problem.

The separate SC4J-SCR comparison agrees on both recorded streams for 412 full replays and 10 partial replays covering 12,921,557 frames. A further 126,227 frames use the modified pause or restart handling and are counted separately. The available retail samples for the canceled Refinery bracket the discrepancy at 6,000 and 6,024. Only the simulator provides the exact reference at 6,004.

## Open observations

- In 2,441 cases PC retained an old primary-image reference outside the live list. StarDroid selects a remaining live image. In 17 cases the PC reused the slot for a death explosion on the next tick, changing which of two live layers it considered primary. This affected 13 Scourge, seven Mutalisk and two Overlord actor updates. No difference was found in the ten tracked live layer properties. Pixel parity remains untested.
- In 131 cases the one-step path's stored region number differs, with two cases overlapping the image group. These include 125 worker sequences, two morph sequences and four clustered spell cases. PC can retain the previous contents of reused storage, including numbers outside the region table. The tests did not show a movement effect. StarDroid does not dereference out-of-range region numbers.
- In the separate 284 stress tests, two Reaver cases use different physical slots from frame 107. All 20 hangar tests agree after reading the queues in logical order.
- Twelve direct damage injections after removal differ on HP, with a random-state and layer difference in one artificially staged building case. The PC routine consumes 9 of 12 HP. StarDroid skips damage to the removed target. The guard was kept. In 96 ordinary attack sequences near Broodling or hallucination expiry, the effect did not recur.

## Checks and limits

The native checks include 4,373 image and continuation assertions, 950 assertions around the transient site and replay seek, and 18 path reuse, turn and save assertions. Java tests covered room state, Nearby ordering, local transport and loopback sockets with eight simulated peers. Package checks verified both Android signatures, the previous signing identity, alignment and all six packaged libraries.

PC cases execute 1.16.1 routines from shared opening states. The replay corpus is checked against previously captured simulator digests. This pass does not certify all Windows frames, audio, pixels, live network play or Android hardware. Strategic AI, UMS and EUD scenarios were excluded. The measurement definitions, evidence and rerun commands are in tests/compare250/README.md.
