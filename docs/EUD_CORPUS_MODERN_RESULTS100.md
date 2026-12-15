# Original EUD map results — test100 (modern)

3 of 8 unchanged original maps passed bounded gameplay profiles.
Explicit timing profile: modern; nominal provider rate: 24.
These are initial gameplay, save and replay checks, not completed winning playthroughs.

| Original map | Result | Detail |
|---|---|---|
| God Tower Defense 4 VZ001 | runtime blocked | FAIL: Unsupported sight range 12 used by vision (supported range 0-11) |
| God Tower Defense 5 V0.10 | runtime blocked | FAIL: Unsupported sight range 12 used by vision (supported range 0-11) |
| Personal Wall Defense VT5 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 5 viewpoints × 1200 frames |
| Data Rescue PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| EUD Sniper Sanctuary II | blocked during startup | FAIL: EUD compatibility: unsupported memory write at 0x006124C8 (trigger 0x191D9F48, player 1, frame 2). |
| EUD Single Dark Defense | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| EUD Bounce Ball II 0.8 | blocked during startup | FAIL: EUD compatibility: unsupported memory read at 0x30000000 (trigger 0x105AF9E0, player 8, frame 2). |
| 336 Bound 1.01 | blocked during startup | FAIL: EUD compatibility: unsupported memory read at 0x0068C144 (trigger 0x1934CA58, player 1, frame 2). |

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement, original W/D-key movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus-modern100.json).
Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.

See [coverage interpretation and remaining gaps](EUD_CORPUS_NOTES100.md) for exact field limits and what has not been established.
