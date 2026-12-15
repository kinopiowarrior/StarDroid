# Original EUD map results — test105 (modern)

5 of 12 unchanged original maps passed bounded gameplay profiles.
Explicit timing profile: modern; nominal provider rate: 24.
These are initial gameplay, save and replay checks, not completed winning playthroughs.

| Original map | Result | Detail |
|---|---|---|
| God Tower Defense 4 VZ001 | authored single-player defeat with one Pylon | Closed-slot solo satisfies the original exactly-one-Pylon/early-round Defeat at frame2; the retained gameplay gate remains failed. Executed node, counter202, saved continuation and exact replay are separately verified.; independently passing modes: smoke, viewpoints |
| God Tower Defense 5 V0.10 | authored single-player defeat with one Pylon | Closed-slot solo satisfies the original exactly-one-Pylon/early-round Defeat at frame2; the retained gameplay gate remains failed. Executed node, counter202, saved continuation and exact replay are separately verified.; independently passing modes: smoke, viewpoints |
| Personal Wall Defense VT5 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 5 viewpoints × 1200 frames |
| Data Rescue PVE | bounded gameplay profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| EUD Keys Movement 003 | runtime blocked | FAIL: Original D/W/A/S triggers did not move civilian toward authored targets in all four directions; independently passing modes: solo |
| EUD Sniper Sanctuary II | gameplay profile failed | Required gameplay evidence was not satisfied.; independently passing modes: smoke, viewpoints |
| EUD Single Dark Defense | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| EUD Bounce Ball II 0.8 | classic placement nonprogress diagnosed | FAIL: Unsupported unit placement: non-advancing collision search (right); authored controls: classic placement nonprogress diagnosed before authored controls; strict companion failed; solo authored controls: classic placement nonprogress diagnosed before authored controls; strict companion failed; one-human LAN authored controls: classic placement nonprogress diagnosed before authored controls; strict companion failed |
| 336 Bound 1.01 | bounded gameplay profile passed | MP 1200 frames, solo 1200 frames, 6 viewpoints × 1200 frames |
| Binggeul Turret Defense 1.5.5 | bounded gameplay profile passed | MP 1888 frames, solo 1888 frames, 6 viewpoints × 1200 frames |
| Random Ability Computer Universe v2.053 | blocked during startup | FAIL: EUD compatibility: unsupported action player context at 0xFFFF1571 (trigger 0x193019F4, player 1, frame 2). |
| Random Hero Defense | runtime blocked | FAIL: Normal movement command did not move an authored co-op unit; authored controls: original controls and continuity verified |

Original map bytes and compiled payloads are unchanged; maps are provided separately from APK/source.
Passing profiles require actual normal movement, original D/W/A/S-key movement or Potato authored EASY selection/waves, native save continuation and exact every-frame replay parity.
Other human peers are idle. Larva and Maze preserve authored controller slots; Survive prohibits single play. These three have no solo gameplay claim.
Bounce remains excluded from supported authored controls: its original raw DAT shrink can leave preplaced spatial footprints inconsistent and cause classic placement nonprogress. All strict control attempts remain visible failures; no replacement geometry behavior is invented.
Supported authored-control scope is explicit: Random Hero Modern occupied multiplayer only. Classic has no applicable supported authored-control companion.
Bounded initial gameplay, not completed wins, all map phases, every custom card, physical Android play or two-phone transport.

Full evidence: [complete corpus](../validation/eud-corpus-modern105.json).
Earlier tower/wall timing guards are recorded in [test98 timing diagnosis](EUD_SPEED_GUARDS98.md).
The separate map ZIP includes every original, readable filenames, source links, author credits and exact file hashes.
