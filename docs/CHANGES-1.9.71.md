# StarDroid 1.9.71

Normal Android edition, build 252. This update changes rendering and audio playback. The simulation, replay format, room protocol and Nearby protocol stay at 251. The save schema stays at 65.

## Graphics

- Classic distortion now keeps the current pixel if sampling to the right would cross a row boundary. Forcing a distortion on a Wraith near the lower-right edge of the playfield exposed 21 mismatched pixels facing one way and 29 facing the other. The six cuts using the stock effect were clean in both builds.
- HD shaders now use high precision for lighting, curves and the three lighting field textures. Terrain lighting and team-color lighting previously differed from the software renderer by one brightness step in 988 and 943 color channels respectively.

The new render paths agreed pixel for pixel across 186 Classic edge and fog frames, 51 existing Classic game scenes and 111 renderer tests with synthetic HD fixtures and Classic controls. The separate 27-case Classic suite also passed. The tests used Mesa llvmpipe on a host computer. They do not measure a mobile GPU, phone frame rates or pixel parity with the Windows renderer.

## Audio

- A looping clip now blends from the last sample to the first when the output rate differs from the source rate. A one-shot still holds its final sample until its exact end.
- Playback now retires a finished voice or wraps the loop as soon as it emits the last output sample. The mixer compensates for fractional rate conversion across blocks. All 64 voices in the simultaneous ending test became available immediately.
- Fades now follow elapsed playback time, independent of loop position. The old 10 ms test loop remained silent. The same recording now reaches full level after 180 ms. A music handoff keeps the outgoing and incoming samples on separate frames.

The timing suite passed 2,318 assertions, including comparisons of 1,629,024 interleaved samples. An integer reference also matched 200 randomized mixes exactly. All 22 generated Ogg streams passed. The 113 game-event checks covered selection, construction, portraits, announcements, panning, visibility and other events.

Of 1,127 distinct filenames in the original sound table, 1,123 were available. Every one decoded, played to completion and passed a separate loop test. The four missing IDs were 86, 104, 105 and 1066. No tested archive supplied them. The decoded animation sound commands and unit response ranges did not use these IDs. Other references, such as a custom map, are possible. No substitute sounds were added.

## Edge cases

| Controlled PC 1.16.1 scenarios | Cases | Frames | Differences |
|---|---:|---:|---:|
| Low health and different attack cooldowns | 360 | 51,120 | 0 |
| Paired spells and moving or expiring targets | 600 | 57,600 | 0 |
| Transport pickups while under attack | 432 | 63,936 | 0 |
| Workers competing for nearly empty mineral patches | 126 | 55,314 | 0 |
| Total | 1,518 | 227,970 | 0 |

These comparisons ran the original PC routines in a controlled host. The recorded fields include units, clocks, routes, active image layers, effects and projectiles. Both builds produced the same records. The tests do not cover every possible input or a complete Windows game.

## Replay limits

All 422 replay results were identical to 1.9.70, including the resumed windows. Ten references cover partial games. The external SC4J-SCR simulator agrees on 420 games. The same two differences remain in r11e440bc6 and r7a46d8dfd. Earlier direct PC checks support StarDroid at the first changed Disruption Web and Plague events. Full PC runs of those two games remain unverified.

The ARM64 and x86-64 APK uses the existing signing certificate. No physical Android device was tested. See tests/compare252/README.md for reproduction instructions.
