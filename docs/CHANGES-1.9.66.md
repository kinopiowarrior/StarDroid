# StarDroid 1.9.66

Normal Android edition, build 247. Both 64-bit targets were rebuilt. Save schema 62 preserves the original rules for older games. Use the same build on both Android peers.

## Gameplay

- Ground movement rejects an immediate crossing at a blocked border even when a longer route connects the regions. This first affected movement on Odyssey at frame 17,449.
- Recall counts the arriving unit when testing placement. This changed the landing positions of groups of 17 and 22. All 84 controlled formations now agree with PC 1.16.1 through 16 updates each.
- A pending hit can land as a Drone becomes an Extractor. In the replay at frame 28,189, the Drone went from 29 to 23 HP.
- An unfinished Photon Cannon returns to idle when an attack turn is pending. The random-number counter for automatic target acquisition now charges the correct category without adding a draw.

## PC replay compatibility

The reader supports a checked subset of build 13515 two-human Brood War Top vs Bottom recordings. Stale references are rejected as unit indexes. Selection history, turn deferrals at the 512-byte limit and backward seeking preserve the recorded command sequence.

Playback of this newer format has separate rules for a Valkyrie's first attack after slot reuse, launch completion, archived Feedback research, worker movement after CancelTrain, Scarab self-destruction, Burrowing after capturing a Drone and Broodling placement on blocked ground. Classic games keep their own rules. On PC 1.16.1, for example, the prior owner must have researched Burrowing.

## What matched

- The original PC 1.16.1 routines ran in an x86 emulator for 491 controlled sequences. The tracked state matched for all 141,574 frames. Terrain tests covered 378,880 tiles and 60,653 region queries on 24 layouts. The old crossing rule failed 7,482 queries. The new one failed zero.
- The separate SC4J-SCR desktop comparison covered 118 complete games and 3,703,604 gameplay frames. All tracked fields agreed on 3,703,603 frames. The earlier Polypoid discrepancy came from 701 differing terrain flags in the desktop input. Supplying matching tile definitions also resolves it on 1.9.65.
- A development build that first read 13515 showed differences in 20 of the 66 paired games. Testing 36 more exposed differences in five more games. Build 246 could not read this format. The counts describe intermediate tests.
- All 225,118 post-start samples from 66 actual Remastered recordings agreed across four groups. The 66 frame-zero snapshots differ and are reported separately. Of 414 additional files scanned, 405 opened and nine used unsupported configurations. Only 102 of those files were compared in play.
- Save and replay continuity passed for builds 246 and 247, including resaving and backward seeking. The APK passed v2 and v3 signing and 16 KB alignment checks.

## Open items

In Fighting Spirit 1.4, paired game 19, an SCV arrives at a canceled Refinery. At frame 6,004, slot 3211 has private marker ID 158 in StarDroid. The desktop simulator reports empty type 228. Using 228 as a native unit table index would exceed the table. The raw comparison retains the difference. All measured fields agree from 6,005 to the finish. The actual PC recording samples 6,000 and 6,024 and cannot settle the intermediate ID.

In Colorless Fate 1.1 the desktop reference returned RESTART at frame 14,988. The matching prefix is separate from the complete games. The next 19,420 frames are unverified.

Controlled PC routines, simulated full replays and sampled PC recordings give different coverage. No entire game was captured live from Windows 1.16.1. Frame comparisons cover simulation state, with no pixel, sound, live network or physical Android testing in this pass. The focus was ordinary play and replays. UMS, EUD and AI campaigns remain outside this pass.

See tests/compare247/README.md for reproduction and validation/parity247.json for individual recordings.
