# StarDroid 1.9.59 · Build 240

Private normal Android build for ARM64 and x86-64.

## Computer spell choices

- The computer checks for conflicting effects again just before committing a spell. Lockdown, Maelstrom, Irradiate, Parasite, Ensnare, Plague and Optical Flare use the PC checks for their respective targets. A cancelled cast does not spend energy.
- After a computer starts a spell through the standard spell order, its ordinary spell decisions wait for that player's next AI update. Other players keep their own timing. The timer follows the rotating PC player update and the later-game change of pace.
- The nearest-target search now checks the unit center at the search boundary and visits candidates in four directions. This corrects the tested equal-distance choices.
- A unit waiting for its first death update can still participate in target choice and area scoring. A friendly hallucination can receive a support order. The AI can consider protected targets in the tested Yamato Gun, Optical Flare, Mind Control and Feedback searches. The separate cast checks still apply.

## Campaign transmissions

A requested speaker can still flash and generate a minimap ping when killed just before the transmission while its sprite is still indexed. Once the unit is gone, the normal alternate-speaker rules apply.

## Compatibility and tests

The new behavior applies to new stock games. Older StarDroid saves and replays keep their recorded rules. Save format 55 records the active player's spell timer, the rotation and the waiting players. The changes bypass custom EUD simulation rules. Use matching build 240 clients for network games.

All 9,583 entries in the previous audit passed in 48,067 host scenes, with comparisons against isolated PC 1.16.1 routines and 800 AI timer samples. The eight behaviors share code across many unit combinations. See tests/compare240/README.md for the coverage and validation/retail-regressions240.json for the suite results. The compatibility fixture for build 236 switches off all later spell rules to match a real older replay.

The results cover controlled engine tests. The complete game was not played on a phone or a PC. New observations in the separate 1.9.59 audit remain open.
