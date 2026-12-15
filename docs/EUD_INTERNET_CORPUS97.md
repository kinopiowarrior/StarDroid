# Original community EUD corpus for test97

`tests/eud_maps97_sources.json` records 19 original map files, their exact SHA256 values and source provenance. Five are the caller's existing test96 fixtures. Fourteen came from public community repositories: five recover previously discussed originals, and nine add new test files across eight map families. The two God Tower versions count as separate files in one family.

Map binaries remain caller-supplied test inputs outside the project and APK. The runner rejects any byte change. Published SCMSCX MPQ hashes and CHK hashes were independently verified; GitHub files were pinned to repository revision `7a3bb0d60e0ade6a3e161e5ff0544b7e7375afa4` and verified against their Git blob IDs and sizes.

| Source | Original map | Corpus role |
|---|---|---|
| [SCMSCX G4Dqc2dr](https://scmscx.com/map/G4Dqc2dr) | EUD Relay Kerrigan5.9 | Recovered earlier original; compiled EUD, gameplay waves |
| [SCMSCX r3h3hgy5](https://scmscx.com/map/r3h3hgy5) | WW2 War in the East2.15 | Recovered earlier original; classic direct memory triggers |
| [SCMSCX xk9hpy5k](https://scmscx.com/map/xk9hpy5k) | Dance with Eevee | Recovered earlier original; compiled EUD and native unit edits |
| [SCMSCX dDzjhH8B](https://scmscx.com/map/dDzjhH8B) | Cute Larva Dodge | Recovered earlier original; asymmetric human roles |
| [SCMSCX97RxyDYs](https://scmscx.com/map/97RxyDYs) | Unknown Person Maze1.4 | Recovered earlier original; classic direct memory triggers |
| [SCMSCX pjprRs9y](https://scmscx.com/map/pjprRs9y) | Zerg Special Force Unlimited | New; compiled EUD, large authored AI scenario |
| [SCMSCX gbgt7z7p](https://scmscx.com/map/gbgt7z7p) | Personal Wall Defense VT5 | New; command cards and unit-information callbacks |
| [SCMSCX cVp94t9G](https://scmscx.com/map/cVp94t9G) | EUD Survive1.2 | New; classic2013 EUD, replay-roster/camera reads |
| [SCMSCX fBBb7Vk4](https://scmscx.com/map/fBBb7Vk4) | HeroCraft2.0 | New; encoded DAT bootstrap and command cards |
| [SCMSCX63gTbhtT](https://scmscx.com/map/63gTbhtT) | Korean Zombie Invasion2.2 | New; protected MPQ and extended resource owner |
| [zidrave/starcraft.maps](https://github.com/zidrave/starcraft.maps/tree/7a3bb0d60e0ade6a3e161e5ff0544b7e7375afa4) | God Tower Defense | New; large compiled payload and image/DAT reads |
| Same pinned repository | God Tower Defense5 V0.10 | New version of the same family |
| Same pinned repository | Tank Defense Kai SE EUD v5.2 | New; custom command-card callbacks |
| Same pinned repository | Turret Defense1.9 (`炮塔防御1.9.scx`) | New; authored21ms frame interval and morph callbacks |

Four other downloaded GitHub maps were inspected but had no genuine EUD reads/writes; they are not counted as EUD coverage. EndWar's repository specifies 1.08, so it was not substituted for 1.16.1 evidence.

## What the tests mean

`probe` is diagnosis only, even when it reaches 1,200 or 6,000 frames. It never counts as gameplay compatibility. Accepted `smoke`/`solo` profiles additionally issue normal native commands after authored setup, verify actual movement or authored waves, continue a native saved checkpoint, and compare every replay frame's canonical hash. Classic direct-memory EUD maps are valid even when the compiled-payload counter is zero. Final corpus acceptance does not count a chooser or idle initialization as gameplay.

A raw harness process may finish normally after an authored early defeat. That is not sufficient for gameplay acceptance. Survive explicitly rejects single play at frame 32; its solo process and exact outcome remain in the evidence, but earn no movement, save or gameplay credit. Its passing scope is multiplayer plus all authored human viewpoints. The final corpus distinguishes process results from the stronger gameplay evidence requirements.

The Larva and Maze fixtures use their actual civilian role in player slot 1; slot 0 has a different map-authored purpose. Their passing profile preserves that controller slot and does not claim solo compatibility. Input attempts may wait for authored intro/setup to create a controllable unit. Saved continuation starts after the input, so no commands are silently omitted during restore. The original Potato fixture retains its explicit authored EASY-location move, and Training retains its ordinary chat event check.

All run limits remain explicit: other human peers may be idle, simulation checks are bounded, and these are not winning playthroughs or physical Android/two-phone tests. Native save/replay evidence, original input hashes, exact compiled source hashes and failure dumps accompany each report.
