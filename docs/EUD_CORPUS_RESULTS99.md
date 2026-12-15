# Original EUD map results — test99 (classic)

15 of 19 unchanged original maps passed bounded gameplay profiles.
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

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus99.json).
Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.
