# StarDroid EUD community maps

32 original community maps. No regression fixtures or maps created for engine testing.
Import this ZIP in StarDroid. The map files are unchanged; credit remains with
their original authors. `SOURCES.json` records provenance, exact hashes and
the build that supplied each compatibility result.

These are bounded compatibility checks, not completed winning playthroughs.
The evidence below was obtained in builds105–111; collecting it here does not
claim a fresh test111 run of every map.

## Settings and multiplayer

- Keep error recovery off for normal play; none of the listed passes required it.
- Modern timing is required for God Tower4/5 and Personal Wall Defense VT5.
- Universe uses 64-bit wireframes and Modern timing in its verified run.
- “Both” means both timing profiles were verified for the stated interaction.
- Maps marked multiplayer need the authored human slots/opposing teams. Closing
  those slots may cause the map itself to end. Idle test peers do not prove
  physical-phone network behavior.
- Legacy Korean text needs Korean decoding if Auto does not recognize it.
  Text language is separate from the timing and wireframe settings.
- Start a fresh Poker match for the terrain fixes. Old affected saves can retain
  the previously missing card-control units.

## Included maps and verified scope

| Map | Settings / setup | Verified scope | Evidence build |
| --- | --- | --- | --- |
| 336 Bound 1.01.scx | Both | Bounded run, saved continuation and exact replay. | 105 |
| [EUD] Vulture COntrol New.scx | Both; multiplayer | Original chooser, driving and first 60-Zealot wave; saved continuation/replay. | 110 |
| [EUD]PokerDefense7SOLO.scx | Both; fresh match | Five visible Reaver card controls and Scarab-driven first-card exchange; Banner has five standard buttons and enabled Mind Control in the bottom-middle slot with working target mode. Omitted-input control, saved continuation and exact replay; an actual human-player ban is unverified. | 110, 111 |
| [EUD]UnderTowerDefence_C2Fix2_.scx | Both; multiplayer | Menus and Round 1 with 156 new enemies; saved continuation/replay. Tower purchases remain unverified. | 110 |
| [GRP] The House 1.27v_ReFix.scx | Both; solo | First-room movement and wooden-bed investigation through the authored training action; saved continuation/replay. | 110 |
| [서바이벌]EUD타워디펜스 5.0.scx | Classic; multiplayer | Builder selection and Insert-key help; saved continuation/replay. Tower construction remains unverified. | 109 |
| Binggeul Turret Defense 1.5.5.scx | Both | Movement and wireframe rendering, saved continuation/replay through an authored defeat at frame 1,888; later rounds unverified. | 105 |
| Cute Larva Dodge.scx | Classic; preserve controller in slot 1; play slot 2 | Bounded run, saved continuation and exact replay. | 105 |
| Dance with Eevee.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Data Rescue PVE.scx | Both | Bounded run, saved continuation and exact replay. | 105 |
| EUD Def Mix 3Turret Ggg2.scx | Classic; multiplayer | Original first-wave start, 300 new P8 Zealots and Zeratul teleport; saved continuation/replay. | 109 |
| EUD Relay Kerrigan 5.9.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| EUD Single Dark Defense.scx | Both | Bounded run, saved continuation and exact replay. | 105 |
| EUD Sniper Sanctuary II.scx | Both | Three safe ordinary moves; saved continuation and replay in solo/multiplayer. Moving into enemy fire can kill the starting Ghost. | 108 |
| EUD Survive 1.2.scx | Classic; multiplayer | Bounded run, saved continuation and exact replay. | 105 |
| Futbol EUD 1.16.1.scx | Classic; multiplayer | Mode selection, start and Burrow input/release; saved continuation/replay. Needs opposing teams. | 105 |
| God Tower Defense 4 VZ001.scx | Modern; multiplayer | Bonus Probe purchase, queue consumption and enemy spawns; saved continuation/replay. Single-player is rejected by the map. | 105 |
| God Tower Defense 5 V0.10.scx | Modern; multiplayer | Bonus Probe purchase, queue consumption and enemy spawns; saved continuation/replay. Single-player is rejected by the map. | 105 |
| HeroCraft 2.0.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Korean Zombie Invasion 2.2.scx | Classic; multiplayer; keep authored Player 8 | Movement and enemy creation; saved continuation/replay. Closing Player 8 removes the objective and ends the map. | 105 |
| Operation Blackout PVE.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Personal Wall Defense VT5.scx | Modern | Bounded run, saved continuation and exact replay. | 105 |
| Potatos Defense EUD.scx | Classic | Original difficulty selection and 6,000-frame execution with enemy creation; saved continuation/replay. | 105 |
| Random Ability Computer Universe v2.053.scx | Modern + 64-bit wireframes; multiplayer | Strict startup, native wireframe rendering, ordinary movement, saved continuation and replay through 1,200 frames. | 109 |
| Shogun total War 쇼군 EUD - 1.scx | Both; multiplayer | First clan chooser, marker transfer, Civilian teleport and 500-mineral award; saved continuation/replay. | 109 |
| Tank Defense Kai SE EUD 5.2.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Training PVE.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Turret Defense 1.9.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Unknown Person Maze 1.4.scx | Classic; preserve controller in slot 1; play slot 2 | Bounded run, saved continuation and exact replay. | 105 |
| Wild Jungler PVE.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| WW2 War in the East 2.15.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |
| Zerg Special Force Unlimited.scx | Classic | Bounded run, saved continuation and exact replay. | 105 |

“Bounded run” covers the map's authored execution, save continuation and exact
replay over the recorded interval. It does not mean
every custom control or later round was exercised. Full evidence is in the
matching StarDroid source archive at the paths in `SOURCES.json`.

## Not included

- EUD Bounce Ball II 0.8.scx: Placement/control behavior remains unresolved; skipped as requested.
- EUD Keys Movement 003.scx: Upward movement remains unresolved; skipped as requested.
- Random Hero Defense.scx: Authored input decoding/command queue was verified, but actual unit displacement and broader gameplay remain unverified.
- Team Micro Wrgame EUD.scx: Requires unsupported Windows x86 injection; strict execution stops at startup.
