# Broad EUD compatibility checklist — test106

Target: useful portable compatibility with common classic EUD maps. Original
maps and triggers remain unchanged. This checklist separates implemented
features, demonstrated map behavior and remaining work.

## The previous nine work items

- [x] Movement-control memory and its native consumers (test105).
- [x] Synchronized mouse position, capture and buttons (test105).
- [x] Common game/unit memory fields with verified consumers (test105).
- [x] Bounded classic graphics support and retained animation/effect checks (test105).
- [ ] Keys Movement's obstructed multiplayer upward sequence.
- [x] Disconnect/drop countdowns and ordered player removal (test105).
- [x] Terrain/path investigation: live edits update local queries; raw terrain
  writes do not automatically rebuild the separate path-region graph.
- [x] Allied/selected chat recipients and map-authored replay controls (test105).
- [x] UMS/EUD capture-the-flag lifecycle with map-authored scoring (test105).

These remain seven implemented items, one resolved terrain-semantics
investigation and one unfinished movement case. This count does not imply
complete compatibility with every map using an implemented feature.

## New text work

- [x] Retain usable STR/STRx tables after incomplete protection sections.
- [x] Match classic string-ID widths while preserving full-width STRx and raw
  trigger/objective storage.
- [x] Carry unsigned text/sound IDs through the Java bridge and actual audio
  consumers, including aliases and null references.
- [x] Provide explicit legacy Korean custom-map decoding and verify actual
  authored glyph pixels without changing archive or interface language.
- [x] Test the unchanged Single Dark Defense through normal start and first-wave
  controls, including its authored messages, saved continuation and exact replay
  in all four Classic/Modern solo/multiplayer profiles.

## Remaining original-map work

- [ ] Keys Movement's obstructed multiplayer W behavior. Solo/unobstructed
  direction checks are separate results.
- [ ] Bounce Ball's actual ball controls, still blocked by the documented
  stationary-unit dimension/placement boundary.
- [ ] Full winning playthroughs of supported maps.
- [ ] Physical Android controls and multi-phone radio testing.

Universe's new diagnosis is recorded separately; an authored out-of-range
classic pointer context is not counted as a compatibility fix. Large excluded
features remain in the [boundaries document](EUD_NEXT_GAPS106.md) rather than this implementation list.

## Release checks

- [x] Verify original executable text-consumer widths (15 static spans).
- [x] Reject mixed test105/test106 Room and Nearby peers before gameplay.
- [x] Run final native text/audio, Java presentation and original-map gates.
- [x] Run retained ordinary UMS/audio and genuine older-save checks.
- [x] Reconstruct the prepared engine from pinned source and ordered patches.
- [x] Build ARM64 and x86-64 and verify update signing and 16 KiB alignment.
- [x] Prepare APK, source ZIP, separate maps ZIP and this checklist for delivery.
- [x] Preserve all 106 existing test maps and add one positive CC0 text/sound
  regression fixture: 107 maps total.

All 11 current-source report gates pass. The four original Single Dark profiles
verify 171 first-wave spawns each, 7,200 replay frames and 1,920 saved-continuation
frames overall. The 12 genuine older-save cases pass 4,320 continuation frames.

Test105's full 80-mode corpus remains historical evidence. Current test106
receipts report their own targeted scope; they do not claim a fresh full corpus
or complete map wins.
