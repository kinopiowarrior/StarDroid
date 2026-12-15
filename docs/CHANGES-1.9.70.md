# StarDroid 1.9.70

The normal Android build is version 251. Use 1.9.70 on all peers in a room or Nearby match. The package ID and signing certificate match 1.9.69.

## Four open findings from 1.9.69

- Animation layers keep track of the original primary image when an overlay outlives it. The engine can recognize the slot when it is reused on the same sprite. Only live images are drawn.
- Rewriting a route with one short step now preserves the same data as PC 1.16.1. The pathfinder validates any region number before using it.
- The five production slots rotate after completion for Reavers, Carriers and buildings. The order shown to the player is unchanged.
- A direct hit can still affect a dying unit while its sprite exists. Once that sprite is gone, the engine ignores the hit before changing health, shields or Defensive Matrix. A forced late hit on a removed Probe exposed the shield problem. A live Probe still takes damage.

## Other fixes found in this pass

- A spell aimed at a unit uses its last position when the target link breaks. This can shift Disruption Web or change who gets hit by Plague. Spells cast at a point keep their original aim.
- Projectile slots keep the previous movement data until the next update replaces it. The engine distinguishes a target's location from the offset destination of a missed shot.
- The Infested Terran attack now creates the missing effect 124 pixels above the unit.

The new stock simulation rules apply to new games. Older StarDroid recordings retain their previous rules. Save schema 65 stores the extra state. The reader accepts schemas 1–65. The upgrade test loaded a schema 64 save produced by the previous engine. Keep a copy of old saves if you plan to downgrade.

## Results

All 22,884 controlled tests matched the measured PC 1.16.1 fields across 4,957,332 frames. Of these, 5,808 sequences had a measured difference in 1.9.69. Many exercise the same underlying behavior.

Of 422 replay files, 420 matched both reference streams from SC4J-SCR. Ten references cover only part of a match. Their continuations were checked separately. Two files on Attitude SE 2.1 diverged.

| Replay | First difference | What changed |
| --- | ---: | --- |
| r11e440bc6 | 30,128 | Two Disruption Web centers moved from (1117, 504) to (1140, 504). |
| r7a46d8dfd | 31,807 | The random state changed. On frame 31,808 the Plague center moved from (1229, 1504) to (1224, 1507). Two Zerglings gained the effect and a Marine avoided it. |

The original PC routines reproduced both local changes when the target link broke. The stationary controls reproduced the earlier results. The references remain unchanged. Full Windows playback of these two files is still unverified.

Across 66 other PC Remastered recordings, all 225,118 stable samples after setup matched. The host tests also covered saves, replay seeking and local multiplayer protocols. There was no physical Android or live cross-device test. These measurements do not establish complete parity for AI decisions, custom triggers, every animation pixel or audio.

See [the verification guide](../tests/compare251/README.md) for test inputs, exclusions and commands.
