# StarDroid 1.9.65

Standard Android build 246. This pass focused on normal player commands, movement, combat, saves, replays and direct LAN. Computer strategy and UMS/EUD were outside the change list.

## What changed

- Newly created units now inherit the speed, velocity and movement directions the PC engine keeps when it reuses a unit slot. Facing and next speed still reset. If the new position equals the old destination, the engine keeps the movement waypoint and avoids a spurious movement command. Old unit pointers are discarded.
- Reused flying units keep the original spacing state. This prevents an extra random draw when a unit becomes visible. Incomplete units also retain the two combat strength values and the impact offset until the simulation replaces them.
- Lurker eggs retain the Hydralisk's Muscular Augments flag through the morph. On GrandLine ten morphs began at frame 16,571. The missing flag lasted 602 frames and was invisible to the original checksum.
- Repeated Unburrow commands can restart a transition in PC recordings and direct PC LAN play. A second command to twelve Lurkers on Python at frame 38,083 exposed the difference. Regular phone taps and recordings made under the Android rules retain duplicate suppression.
- A triggered Spider Mine can take damage during its detonation frame. With a 12-point hit in the controlled sequence, a 20 HP mine fell to 8 and a 9 HP mine died. The guard still blocks further damage once death processing has begun.
- A host greeting arriving before both players have lobby seats used to disappear. The client now holds up to 16 valid host lines until both seats exist and the room listener has received the roster. The two channel arrival orders have regression tests. Invalid messages and unknown senders do not gain access to chat.
- Save schema 61 stores the dormant movement, flight and combat fields used on the next allocation. Android multiplayer also hashes them. The reader accepts earlier schemas and keeps their original simulation rules. Android peers should use matching versions. The PC network packet format is unchanged.

## Full matches

The two native runs used the same 17 normal recordings. They agree byte for byte on every frame fingerprint, selection log, main trace and additional trace. The comparison peer is SC4J-SCR with the same classic game data. It is an independent desktop simulation. Complete Windows playback and physical Android gameplay remain untested.

| Main test | 1.9.64 | 1.9.65 |
| --- | ---: | ---: |
| Entire matches agreeing | 2 of 17 | 16 of 17 |
| Frames agreeing | 173,664 | 405,043 |
| Frames differing | 241,590 | 10,211 |
| Unresolved selection references | 17,492 | 86 |

The main check covers the visible unit checksum, random state and all eight mineral balances. It excludes frame zero. Both builds processed 129,124 commands and 60,394 recorded selection references over 415,254 frames. The remaining 86 references point to units seen one to eight frames earlier. Of these, 78 were last observed dying. A reference arriving too late does not establish a defect.

Six additional groups check gas, unit identity, raw health and energy, orders and targets, motion, and movement flags and waypoints. They agree in 16 matches and on 405,007 frames. The only disagreement in either comparison is Polypoid 1.60, a newer recording. All 15 classic recordings agree across both comparisons. A matching checksum does not establish that every hidden field or every other recording is correct.

On Polypoid the movement flags and destination of a neutral animal already differ during setup. Its first position discrepancy changes the main checksum at frame 8. The isolated PC check followed that animal for the entire 10,247-frame recording. Twenty-nine of 30 fields matched on every frame. The order processing timer differed on 8,890 frames starting at 458. A separate check using the unit's preceding rank in the full active list predicted the host timer at all 69 redistributions and on every intervening frame. The PC fixture contains one animal and uses the native terrain. This supports the observed route but cannot settle the whole match. No replay-specific correction was applied.

On Fighting Spirit, frame 25,909 and frame 25,924 now match the desktop simulation. The full game registers lethal damage to a detonating mine on each frame. With other actor updates and existing shots omitted the native and PC fixtures both retain 20 HP. The full game and the isolated test answer different questions.

## Direct checks against PC 1.16.1

The test harness runs the supplied x86 routines under Unicorn. Isolated scenes share an opening state and terrain. Unit and projectile logic advances without later state corrections. This does not run a full Windows match.

- All 1,690 controlled sequences matched over 500,753 frames on three maps. The previous release differed in 20 sequences on 4,892 frames. The additions cover 121 mine encounters, 90 burrow sequences, 44 morphs and 256 directions at the disputed Polypoid location.
- The original allocator agreed in 460 cases across 115 unit types and four slot conditions, with 27 values checked per case.
- The earlier continuous suite passed its 2,443 scenarios over 559,001 frames during the pass. The suites overlap in mechanics and the results should be read separately.
- The regression run covered 33 groups and 99 checks, including compilation. It included 64 campaign starts through frame 600 and two runs through frame 1,600. Saves and replays from builds 245 and 246 continued identically through the recorded checkpoints. The later focused run passed 62 checks on allocation, saves, input and mine damage.

## Network checks

The 1,300-frame two-player run and the three-player departure check reported zero synchronization mismatches. A second desktop simulation continued after the original host exited. These tests use the Remastered network profile on IPv4 loopback. The packet suite checked 1,389 recorded provider packets and 69 recorded Windows sync inputs. It also passed 51 lobby and chat checks.

Earlier attempts stalled during lobby chat and once at frame 59. The full suite passed under lower load before the host chat fix. A deterministic test then demonstrated message loss when the greeting arrived before the roster. Both arrival orders now pass. The earlier logs do not establish the cause of each stall. The release kept the game timeouts unchanged.

## Reproduction

See BUILD-1.9.65.txt and tests/compare246/README.md. The validation folder contains replay identities, hashes, differences, the Polypoid time series, PC fixture results and test reports. The full-game tests exercise simulation state. Rendering accuracy, audio parity, touch latency and a live phone-to-Windows session require separate testing.
