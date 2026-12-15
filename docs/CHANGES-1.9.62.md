# StarDroid 1.9.62

Normal Android edition, build 243. This update changes scoring, custom map triggers and match statistics. AI decisions stay as they were in 1.9.61, including the requested Dark Archon targeting behavior.

## In a match

- Destroying a Refinery, Extractor or Assimilator adds 150, 75 or 150 points respectively. Each counts as a razing and a building lost. A mineral field or an empty geyser still earns no points.
- A map's Set Score actions now affect the final Units, Structures and Overview totals. A later kill or completed unit still adds its own points. The map's Custom score stays separate from these tabs.
- Any Unit kill checks now add Men and Buildings. Destroying a Cocoon still counts as a Cocoon kill. It no longer advances an Any Unit objective. Most Kills, Least Kills, Leaderboard Kills and Leaderboard Goal Kills use the same calculation.
- All Players death conditions include player slots 9 through 12. For example, a neutral unit's death can complete an objective. Inactive slots among the first eight remain excluded from that group.
- Set Deaths, Add and Subtract can target slots 1 through 8 directly, including closed slots. Ordinary actions cannot overwrite slots 9 through 12. This corrects the earlier assumption about writable extra slots in the build 223 notes.
- Setting All Players to Enemy keeps the trigger owner allied to itself. Targeting the owner alone cannot change its own alliance mode.
- A map that changes one alliance only updates the other allies when the owner's allied victory mode changes.
- Most and Least conditions use the active roster. Tests cover inactive owners, including eliminated and departed players. This edge case mostly appears in controlled tests.

## Android match records

- A negative mineral or gas balance after a grant or refund no longer causes the profile to discard the entire match. Score adjustments can also carry a signed 32-bit value. Malformed numbers, negative losses and duplicate results still fail validation.
- Replay positions and new player statistics now use the same 42 ms display interval as save details and results. At 88,800 frames the time changes from 1:01:40 to 1:02:09. Existing historical totals remain intact. Playback speed and the 16-frame trigger second are unchanged.

## Verification

The original PC 1.16.1 routines and the host build of the Android engine received the same controlled inputs. Each row can contain several output values. A single change can affect hundreds of cases.

| PC comparison | Rows | Changed from build 242 | Remaining differences |
| --- | ---: | ---: | ---: |
| Losses and kills | 1,824 | 971 | 0 |
| Conditions | 14,592 | 490 | 0 |
| Counter actions | 14,256 | 816 | 0 |
| Alliances | 2,112 | 541 | 0 |
| Ground and fog orders | 2,610 | 0 | 0 |
| Ranked leaderboards | 2,448 | 61 | 0 |
| Final score components | 864 | 550 | 0 |
| Supply and production | 2,052 | 0 | 0 |
| Countdown actions | 216 | 0 | 0 |
| Switches | 2,048 | 0 | 0 |
| **Total** | **43,022** | **3,429** | **0** |

The engine destroyed the three gas structures and checked the 375 points, three razings and three losses across a save, restore and 150 additional frames. Other tests cover a Cocoon, neutral death, goal leaderboard, score edits and a second save. All 64 campaign starts ran to frame 600, with two extended to 1,600. The 242 writer and 243 reader agree at frames 300, 450 and 600 after restore and during replay seeking.

Save schema 58 reads versions 1 through 58. Earlier saves and StarDroid replay origins retain their old rules. The new simulation changes are disabled for extended-trigger maps. The two Android presentation and record-keeping fixes apply to newly displayed and recorded results. Use the same build on all multiplayer devices.

This is a controlled comparison. It includes unusual combinations, unused unit types and extreme counter values. No physical phone, live LAN match or full campaign playthrough was tested. This release does not claim full equivalence in untested situations.

[Comparison guide](../tests/compare243/README.md) · [Validation results](../validation/retail-regressions243.json) · [Build instructions](archive/BUILD-1.9.62.txt)
