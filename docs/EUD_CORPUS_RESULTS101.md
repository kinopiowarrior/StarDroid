# Original EUD map results — test101 (classic)

16 of 28 unchanged original maps passed bounded gameplay profiles.
Explicit timing profile: classic; nominal provider rate: 24.
These are initial gameplay, save and replay checks, not completed winning playthroughs.

| Original map | Result | Detail |
|---|---|---|
| God Tower Defense 4 VZ001 | blocked during startup | timing representation rejected by authored startup check |
| Tank Defense Kai SE EUD 5.2 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| Turret Defense 1.9 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 7 viewpoints × 1200 frames |
| God Tower Defense 5 V0.10 | blocked during startup | timing representation rejected by authored startup check |
| EUD Relay Kerrigan 5.9 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| WW2 War in the East 2.15 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 7 viewpoints × 1200 frames |
| Dance with Eevee | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 6 viewpoints × 1200 frames |
| Cute Larva Dodge | bounded gameplay profile passed | MP 1200 frames; multiplayer only, 8 viewpoints × 1200 frames |
| Unknown Person Maze 1.4 | bounded gameplay profile passed | MP 1200 frames; multiplayer only, 6 viewpoints × 1200 frames |
| Zerg Special Force Unlimited | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 5 viewpoints × 1200 frames |
| Personal Wall Defense VT5 | blocked during startup | timing representation rejected by authored startup check |
| EUD Survive 1.2 | bounded gameplay profile passed | MP 1200 frames; multiplayer only, 5 viewpoints × 1200 frames |
| HeroCraft 2.0 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| Korean Zombie Invasion 2.2 | gameplay profile failed | FAIL: Map showed no native gameplay activity |
| Potatos Defense EUD | bounded gameplay profile passed | MP 6000 frames, solo 3054 frames, 3 viewpoints × 1200 frames |
| Data Rescue PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Operation Blackout PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Training PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Wild Jungler PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| EUD Keys Movement 003 | runtime blocked | FAIL: Original W/D triggers did not move civilian in both directions |
| Futbol EUD 1.16.1 | authored controls not verified | FAIL: Normal movement command did not move an authored co-op unit |
| EUD Sniper Sanctuary II | blocked during startup | FAIL: EUD compatibility: unsupported persistent write to read-only data at 0x005DA404 (trigger 0x191DECF4, player 1, frame 2). |
| EUD Single Dark Defense | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| EUD Bounce Ball II 0.8 | blocked during startup | FAIL: EUD compatibility: unsupported memory read at 0x0068C234 (trigger 0x1087F320, player 8, frame 2). |
| 336 Bound 1.01 | runtime blocked | FAIL: EUD compatibility: unsupported memory write at 0x0061B024 (trigger 0x193571A8, player 1, frame 4). |
| Binggeul Turret Defense 1.5.5 | blocked during startup | FAIL: EUD compatibility: unsupported memory write at 0x76007238 (trigger 0x19997474, player 1, frame 2). |
| Random Ability Computer Universe v2.053 | blocked during startup | FAIL: EUD compatibility: unsupported action player context at 0xFFFF1571 (trigger 0x193019F4, player 1, frame 2). |
| Random Hero Defense | blocked during startup | FAIL: EUD compatibility: unsupported memory read at 0x00000000 (trigger 0x19A8CC28, player 1, frame 2). |

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement, original W/D-key movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus101.json).
Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.

Futbol coverage note: the generic movement assertion did not demonstrate its authored controls. The full profile remains failed, but this alone does not prove that the map is broken. See [remaining-gap interpretation](EUD_NEXT_GAPS101.md).
