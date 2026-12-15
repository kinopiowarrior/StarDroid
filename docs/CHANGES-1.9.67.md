# StarDroid 1.9.67

Normal Android edition, build 248. Both Android peers should use the same version. The save format advances to schema 63. Older saves and StarDroid recordings retain their previous rule set.

## Changes to normal games

- A shared vision command preserves the issuing player's sight. A mask that omits the issuer can no longer remove their view of their own units.
- An explicit Harvest2 command aimed only at a remembered resource no longer interrupts the worker. The command receiver follows the PC rule even when the sender generated this command. Actual resource targets retain ordinary gathering.
- Capturing a Carrier or Reaver during production preserves the cancellation timeline. The current child stays attached until its removal update. This prevents premature Interceptor repair and preserves the random draw on the completion frame.
- A hit already in flight can damage a dying unit before its death order runs. A lethal hit earns one kill. The check still excludes completed removal, zero health and cancellations triggered by that hit.

## Replay playback

The 13515 reader advances past complete legacy orders with invalid arguments inside the retained command buffer. It also handles recorded player departures in the replay simulation. A later Burrow now runs in game 175. The recorded departure in game 158 transfers 209 units. Truncated commands, pause and restart remain excluded from fragment decoding.

## Measured results

The previous 14 replay differences covered 165,936 frames. All 14 match through their available desktop traces. Across 422 SC4J-SCR comparisons there is one remaining differing frame out of 12,921,557. In game 19 on Fighting Spirit, a canceled Refinery marker has type 158 locally and 228 on the desktop at frame 6,004. The native type table has entries 0 through 227. The difference is retained. The two runs agree from 6,005 to the end.

Of 412 uninterrupted pairs, 411 match completely. Ten pairs have a shorter desktop reference. A separate diagnostic skipped restart and pause from the first blocked frame. Its prefixes match the standard desktop digests. All 126,227 additional frames match under that condition.

The controlled 1.16.1 tests match on the measured gameplay fields across 6,868 sequences and 1,085,524 frames. The previous 32 reports of inconsistent air splash came from a 128 × 128 search bound in the test setup. The executable's initialization routine computes 256 × 160 from the supplied data. The air cases pass with those bounds. This correction affects the test setup. Damage timing accounts for the 32 Infested Terran cases.

## New observations left for review

The separate image and order tests cover 1,362 sequences. They overlap 502 inputs from the gameplay tests. The first two order entries agree, including targets and positions. Of the live image stacks, 1,109 agree on every checked frame. The other 253 fall into three groups.

- In 90 burrow tests and 70 Spider Mine tests, detected markers can retain partial transparency. PC uses normal drawing on those layers. The Classic draw comparison demonstrates the difference on the supplied Weave terrain.
- In 38 Infested Terran sequences, executing an empty attack animation on PC produces frame numbers beyond the actual image file. StarDroid keeps valid frames. A later animation or wait difference occurs in 30 of the 38 cases. The gameplay fields agree in these tests.
- In 55 cloak transitions, PC chooses a viewer-dependent draw mode earlier. StarDroid performs part of that choice at render time. These internal mode numbers alone do not establish a visible defect.

Another 204 cases agree on the live layers while the PC primary pointer references an image outside the live list. These do not count as visible differences.

The tests did not measure on-device performance, sound, online play, AI decision making or UMS/EUD. See tests/compare248/README.md for procedures and evidence.
