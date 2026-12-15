# EUD test build 108

Test108 continues from the exact delivered test107 source. It adds shared
classic EUD behavior while keeping the original community maps unchanged.

## New compatibility

| Change | Result |
| --- | --- |
| Nine CUnit status timers | Persistent byte writes for defensive matrix, stim, ensnare, lockdown, irradiate, stasis, plague, storm suppression and maelstrom reach the existing native consumers. |
| Three authored command packets | TrainUnit, MergeArchon and MergeDarkArchon run the normal production and merge actions, including their ordinary refusal rules. |
| Selection ownership | Select and ShiftSelect reject foreign units added after the first accepted unit. The first foreign unit remains available for inspection, as in the classic client. This also fixes mixed-owner Templar merges through ordinary commands. |
| Sprite pixel hit testing | Selection tests read the first run even at x=0 and skip literal pixel payloads correctly. These shared fixes apply to ordinary and EUD-modified sprites. |

Timer writes retain raw memory semantics: they do not synthesize a spell cast,
its images, flags or immediate speed-cache refresh. Existing spells can have
their duration changed and expire through the normal engine. See
[timer semantics](EUD_STATUS_TIMERS108.md),
[authored commands](eud-commands108.md) and
[sprite hit testing](EUD_GRAPHICS108.md) for exact supported fields and bounds.

The sprite change does not add arbitrary pixel pointers or nonempty undeclared
GRP frames. The classic loader relocates only declared frame pointers; treating
an undeclared pointer word as a file offset would implement the wrong behavior.
The earlier bounded empty-frame support is retained.

## Sniper Sanctuary

The earlier solo test's leftward Move enters enemy fire. Two seven-damage hits
from Player7's Sarah Kerrigan kill the starting Ghost, which has eleven HP;
the unchanged map then runs its defeat trigger. The projectile is weapon56,
repurposed by the map's own damage, hit-type and range writes. It is not a
missing-input or disappearing-unit fix.

A separate safe route now has current-source solo/multiplayer control, saved
continuation and replay coverage under both timing profiles. The causal combat
trace remains an explicitly separate diagnostic. Neither establishes a complete
winning playthrough or dynamic parity with the original client. See the
[Sniper evidence](EUD_SNIPER108.md).

## Map options and text

The test107 EUD options popup is retained above detected EUD maps' thumbnails.
It contains the Classic/Modern profile and map-text language. Confidently
ordinary maps hide that button and offer **Text language** through the
thumbnail's map-info popup; uncertain maps keep EUD options accessible.

The saved language preference remains shared across custom maps and local to
each device. For legacy Korean map text, choose **한국어 (Korean)**. Valid UTF-8
still has priority. The app/interface language and imported archive language
are separate. Test106's briefing/on-screen text and audio corrections remain
in place; test108 makes no new text-decoder change.

Old Single Dark Defense saves that already contain test105's collapsed string
table still need a fresh match. Existing saved Unicode dialogue keeps its
stored text; the selected language applies to newly decoded content.

## Saves and multiplayer

Save schema18 is unchanged: these timer bytes and their tick phase were already
serialized. Lockstep hashes now include the nine timers and phase, including
retained dead-unit records. **Use test108 on every multiplayer device.** Room
protocol77 rejects the previous protocol76 before simulation; Nearby and
replay engine identifiers advance to108.

## Validation

The release uses twelve current test108 reports covering the three native
feature areas and their reference evidence, Sniper's safe route and separate
combat diagnostic, ordinary UMS, popup/detection, protocol and genuine older-save
migration. Exact source, input and binary hashes are recorded in the reports;
the release manifest binds them to the signed APK.

All twelve required reports pass their defined scope:

| Area | Verified scope |
| --- | --- |
| Status timers and static reference | 177,269 checks; all byte values, actual effects and expiry; 2,880 recorded and 7,200 replay frames; 33 pinned instruction witnesses. |
| Authored commands and ownership | 9,885 checks; actual training and both completed merges; 13,894 saved-continuation and 6,272 exact replay frames; seven retail witnesses. |
| Sprite hit testing and static reference | 6,535 checks, 30 render comparisons, 2,812 raw-hit comparisons and the actual unit click consumer; 1,600 retained replay and 544 saved-continuation frames; 29 static witnesses. |
| Sniper safe route | Four contexts; 23,596 checks, 7,200 recorded frames, 1,920 saved-continuation frames and 7,200 exact replay frames. |
| Sniper combat diagnosis | Two profiles; 2,060 checks, 60 saved-continuation, 348 replay and 1,400 omitted-input frames; expected defeat at frame174 remains diagnostic-only, with mapCompatibilityPassed=false. |
| Ordinary UMS | 1,542 checks across five routes: actual combat/victory, ordinary Move/defeat, recycled slots, 1,441 exact replay frames and a 2,400-frame cooperative lockstep/save case. |
| EUD options | 902 checks, eight prepared-lobby cases and sixteen visually reviewed captures. |
| EUD detection | 379 distinct Java assertions and 150 native-admission comparisons: 39 fixtures, all 109 pack maps and two bundled ordinary maps. Both new regression maps expose EUD options before launch. |
| Genuine older saves | Eighteen real test102–107 saves; 309,216 checks, 6,480 continuation frames and 40 nondefault player-remap restorations. |
| Protocol | 447 current/mixed-build checks plus 84,909 retained Room checks; 122 Room and 152 Nearby simulation frames. |

The [checklist](EUD_CHECKLIST108.md) records final release acceptance. Historical
test105 corpus reports, test106 text evidence and test107 diagnostics retain
their original build and scope. These targeted gates do not establish a fresh
full-corpus run, complete map wins, physical Android controls or multi-phone
radio behavior. Host popup rendering uses production Java callbacks and imported
fonts with a host Canvas; it is not an Android device test.

## Remaining work and files

Keys Movement's obstructed multiplayer W sequence, Bounce Ball control and
Universe remain unresolved. [Future implementation notes](EUD_DEFERRED_IMPLEMENTATION108.md)
describe the missing evidence and larger features outside this cycle.

The release contains the signed APK, source ZIP, separate maps ZIP and updated
checklist. Both Android ABIs are freshly built, signed with the delivered
test107 certificate and verified for 16 KiB alignment. The actual source ZIP
reconstructs the native engine and preserves all 1,987 historical validation
files. The map pack retains all 107 previous maps byte-for-byte and adds two
original CC0 regression maps for status timers and authored production/merges:
109 maps in total, including the same 28 community originals. No map is changed
to turn a failed control into a compatibility pass. Original game archives,
executable reference bytes, signing material and private captures are excluded.
