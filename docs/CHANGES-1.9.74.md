# StarDroid 1.9.74

Android build 255. This update targets the original campaign with Hard turned off.

- Map guards start at their posts. Idle guards, unattached workers and civilians now follow the unit's idle order and timer. Burrowed Lurkers keep their guard cycle. Eligible stationary guards can burrow or enter Siege Mode at their post.
- Town workers select resources on their own order ticks and continue working after their first delivery. This restores mineral income for the stalled computer town observed in Eye for an Eye.
- The first pass of automatic guard replacement, bunker staffing and ordinary spending waits for the opening defense setup. This timing is an approximation. Research and construction can still begin on different frames from PC.
- Carriers and Reavers request further hangar units while their queues have space. Vulture guards with the required ability choose defended regions for mines. Regional reinforcements can spread around the destination, with a fallback for points outside the map or on disconnected terrain.
- Attack groups recruit on the player’s scheduled turn. Troops still in production reduce the number called up, including pairs from Zerg eggs. They cannot satisfy the departure check. Recruitment favors nearby available troops and respects health and shield limits. The guard manager now uses the same saved player rotation.
- Replay compatibility uses engine build 255. The save format stays at 66. Use matching builds for multiplayer.

## Verification

All 272 Normal scenarios across 64 entries finished their test windows or reached a mission result. No repeated attack instruction exceeded the 3,000-tick limit. The 1,228 isolated attack selections agreed with PC on staging, destination and next random state. All three Omega opponents departed in the extended stress test.

Independent recordings still diverge. Of 20,104 matched frame numbers, 1,696 agreed on all tracked fields, compared with 171 using the previous build and the same initialization. The leading script differed on 944 frames, down from 7,536. Staging differed on 3,314 frames, down from 3,375. First Strike cleared staging 124 frames early in the main recording and 310 early in the additional recording. Production, movements, combat, random choices and trigger timing remain open.

Hard tuning and skirmish logic were left alone. Both difficulties share campaign map setup. The 1,800 skirmish reference hashes were unchanged. See tests/compare255/README.md for coverage and limitations.
