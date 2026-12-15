# Original EUD map results — test98

15 of 19 unchanged original maps passed bounded gameplay profiles.
These are initial gameplay, save and replay checks, not completed winning playthroughs.

Across 48 mode attempts, 44 passed, covering 78 human viewpoints and 78,654 exact replay frames. All five caller-supplied maps retained their passing profiles.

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
| Korean Zombie Invasion 2.2 | MP components passed; full declared profile failed | MP 1200 frames with movement/save/replay; 7 viewpoints × 1200 frames passed. Tested P1-only solo ends in authored P8-objective loss at frame 123. |
| Potatos Defense EUD | bounded gameplay profile passed | MP 6000 frames, solo 3054 frames, 3 viewpoints × 1200 frames |
| Data Rescue PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Operation Blackout PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Training PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Wild Jungler PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus98.json).
The traced tower/wall startup guards are explained in [timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.

Zombie's multiplayer run verified ordinary movement, 205 enemy units created after startup, save continuation from frame 240 to 720, and all 1200 replay frames. All seven human viewpoints also matched for 1200 frames each. Its tested P1-only solo session closes P8, removing the authored Overmind objective; original trigger 23 waits 5000ms and defeats the players. That failed solo run and failed full declared profile remain in the count above. Other solo roles were not tested, and a blanket solo prohibition is not claimed. See the [exact original/live trigger diagnosis](../validation/eud-zombie-solo98.json).
