# Original EUD map results — test103 (modern)

5 of 12 unchanged original maps passed bounded gameplay profiles.
Explicit timing profile: modern; nominal provider rate: 24.
These are initial gameplay, save and replay checks, not completed winning playthroughs.

| Original map | Result | Detail |
|---|---|---|
| God Tower Defense 4 VZ001 | runtime blocked | FAIL: Normal movement command did not move an authored co-op unit |
| God Tower Defense 5 V0.10 | runtime blocked | FAIL: Normal movement command did not move an authored co-op unit |
| Personal Wall Defense VT5 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 5 viewpoints × 1200 frames |
| Data Rescue PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| EUD Keys Movement 003 | runtime blocked | FAIL: Original W/D triggers did not move civilian in both directions |
| EUD Sniper Sanctuary II | runtime blocked | FAIL: EUD compatibility: unsupported memory write at 0x0059CC78 (trigger 0x104584A0, player 1, frame 10). |
| EUD Single Dark Defense | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| EUD Bounce Ball II 0.8 | blocked during startup | FAIL: EUD compatibility: unsupported memory write at 0x0058D718 (trigger 0x109692D0, player 8, frame 2). |
| 336 Bound 1.01 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 6 viewpoints × 1200 frames |
| Binggeul Turret Defense 1.5.5 | bounded gameplay profile passed | MP 1888 frames, solo 1888 frames, 6 viewpoints × 1200 frames |
| Random Ability Computer Universe v2.053 | blocked during startup | FAIL: EUD compatibility: unsupported action player context at 0xFFFF1571 (trigger 0x193019F4, player 1, frame 2). |
| Random Hero Defense | blocked during startup | FAIL: EUD compatibility: unsupported memory write at 0x00669A40 (trigger 0x195F080C, player 1, frame 2). |

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement, original W/D-key movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus-modern103.json).
Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.
