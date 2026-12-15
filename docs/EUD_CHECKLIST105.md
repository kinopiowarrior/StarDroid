# Broad EUD compatibility checklist

Baseline: delivered test104. Target: useful, portable compatibility with common
classic EUD maps. Original maps and their triggers stay unchanged. A checked
implementation requires real engine behavior and focused validation; a map is
counted separately only after its required gameplay checks pass.

## Implementation

- [x] Movement-control memory: all raw byte values, native creation and speed refresh, save and replay.
- [x] Synchronized mouse input: position, capture and buttons, with Android Map keys controls.
- [x] Local input context: the sole initial human client in solo and one-human network rooms, including computer-owned triggers.
- [x] Classic command buffers: real native selection, control groups, movement, default orders, stop, hold and unpaused Resume consumption.
- [x] Common memory: repulsion, reserved unit storage, production queues, player names/forces and verified fields of retained dying units, with actual consumers and lifecycle rules.
- [x] Classic graphics: attached image frame edits, source-backed empty frame headers, save validation, selection-circle remapping and retained redraw/palette/wireframe behavior.
- [x] Retain the earlier extended-sight support, including range 12, and validate native visibility, saves and replay on the combined build.
- [x] Validate the retained animation and weapon-effect combinations with real effects, saved continuation and replay. Untested or rejected combinations remain listed in the boundaries document.
- [x] Camera origins: independent current and old screen coordinates with owner-pass updates.
- [x] Trigger location operands: verified Move Location and Move Unit field widths, including padded source bytes.
- [x] Native beacon initialization: recycled unit storage no longer leaks pointer fragments into saved continuation.
- [x] Native gameplay fixes: Drone construction cleanup, Arbiter cloak searches and fighter production queue completion.
- [x] Authored Wait timing: live Fastest interval and unsigned timers.
- [x] Terrain/path behavior: live edits and local movement queries, preserving the separate cached path-region graph.
- [x] Capture the flag: placement, spawn, pickup, carrying, death/drop, return and capture; map triggers control scoring and victory.
- [x] Chat recipient modes: allied and selected-player recipients with ordered input and replay.
- [x] Map-authored replay controls: existing playback consumers and deterministic checks.
- [x] Disconnect/drop countdowns: map-visible timestamps, ordered player removal and continued play for survivors.
- [x] Placement nonprogress: report the proven stale-bounds failure instead of hanging, preserving valid placement behavior.

These checks record implemented behavior with focused evidence. All 44 feature
and diagnostic reports now pass against the combined source. Original-map
completion and delivery are tracked separately below.

## Original-map acceptance

- [x] Complete the final unchanged-map corpus runs and retain every failed mode in the reports: 28 original maps, 80 passing modes and 19 maps with at least one complete bounded profile.
- [x] Verify Random Hero Defense's authored mouse command and decoded event on the final combined source: Modern profile, 1,600 live/replay frames, save continuation and five human viewpoints.
- [ ] Bounce Ball's actual A/D/W ball response. Currently blocked by its preplaced-unit dimension/placement failure; ordinary solo is also rejected by the map's own triggers.
- [ ] Keys Movement's obstructed multiplayer upward movement. Solo and unobstructed four-direction tests pass; full retail execution parity is not established for the obstructed sequence.

## Validation and delivery

- [x] Preserve all 70 passing test104 map modes and pass the retained ordinary UMS/campaign/audio gates.
- [x] Run original-map checks with authored input, save continuation, replay and player viewpoints: 145 viewpoint checks and 121,406 exact ordinary-mode replay frames, plus separate control and terminal checks.
- [x] Verify nine genuine schema15/16/17 saves, including schema17 written by unchanged test104.
- [x] Reconstruct the engine from pinned source and all 134 ordered patches.
- [x] Build and verify ARM64 and x86-64, the signed update APK, the unchanged signing identity and 16 KiB alignment.
- [x] Preserve all 63 existing test maps and add 43 original regression maps: 106 maps total.
- [x] Prepare the APK, source ZIP, separate test map ZIP and this checklist for delivery.
- [ ] Physical Android and multi-phone testing. Requires real devices; host simulation alone cannot complete this item.
- [ ] Full winning playthroughs of supported maps. Bounded automated runs alone cannot complete this item.

## Status notes

Test105 completes the bounded implementation and automated validation recorded
above. The unchecked original-map goals and device/full-playthrough work remain
unfinished. Passing modes are test configurations, not distinct maps or completed
wins. The ten newly passing modes cover Futbol Classic, Sniper in both timings,
and God Tower 4/5 Modern; their failed solo duration checks remain visible.

The [remaining boundaries](EUD_NEXT_GAPS105.md) document the excluded large
features separately from this checklist. Passing a focused feature test does
not establish that every map using that feature is playable.
