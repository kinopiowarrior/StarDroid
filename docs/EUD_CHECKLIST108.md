# Broad EUD compatibility checklist — test108

Target: useful shared behavior for classic EUD maps, with unchanged original
maps. This is a checklist of bounded work, not a claim of complete EUD support.

## Previous nine work items

- [x] Movement-control memory and its native consumers (test105).
- [x] Synchronized mouse position, capture and buttons (test105).
- [x] Common game/unit memory fields with verified consumers (test105; nine status timers added in test108).
- [x] Bounded classic graphics and animation/effect checks (test105; two sprite hit-test corrections added in test108).
- [ ] Keys Movement's obstructed multiplayer upward sequence.
- [x] Disconnect/drop countdowns and ordered player removal (test105).
- [x] Terrain/path semantics investigated: live local queries update; raw writes do not automatically rebuild the separate path-region graph.
- [x] Allied/selected chat recipients and map-authored replay controls (test105).
- [x] UMS/EUD capture-the-flag lifecycle with map-authored scoring (test105).

That remains seven implemented items, one resolved terrain-semantics
investigation and one unfinished movement case. Test108 expands two implemented
areas; it does not turn that count into a percentage of all EUD programs.

## Retained text and map options

- [x] Protected STR/STRx tables, string-ID widths, unsigned text/sound bridge and actual audio consumers (test106).
- [x] Legacy Korean decoding with UTF-8 priority (test106).
- [x] Single Dark Defense start, first wave, text, saved continuation and exact replay under both profiles in solo/multiplayer (test106 evidence).
- [x] EUD options popup above the thumbnail with profile and text language (test107, rechecked in test108).
- [x] Hide EUD controls for confidently ordinary maps; keep language in their map-info popup and retain access for uncertain maps.
- [x] Preserve the saved language value and refresh map/lobby text after changes.

## New test108 work

- [x] Persistent writes for all nine classic CUnit spell/status timer bytes, with native expiry/damage/disable/cooldown consumers and raw-write distinctions.
- [x] Include timers and their tick phase in synchronized hashes; retain save schema18.
- [x] Verify authored TrainUnit, MergeArchon and MergeDarkArchon acceptance, saves and replay on test108.
- [x] Verify ownership and pixel hit-test selection behavior on test108.
- [x] Verify Sniper Sanctuary's safe route through saved continuation/replay and separately trace its original combat-loss case.
- [x] Document the undeclared GRP pointer/relocation boundary; exclude the unproven decoder extension.
- [x] Retest ordinary UMS, the options popup and map classification against frozen test108 sources.
- [x] Verify eighteen genuine test102–107 saves migrate and continue in test108.
- [x] Validate Room77/Nearby108 compatibility and rejection of older multiplayer builds.
- [x] Build/sign both Android ABIs, verify source reconstruction and actual archives, and prepare the four release files.

## Still open

- [ ] Keys Movement obstructed multiplayer W control.
- [ ] Bounce Ball actual ball-control acceptance.
- [ ] Universe expected-client/layout identification and successful guard branch.
- [ ] Complete winning playthroughs of supported maps.
- [ ] Physical Android controls and multi-phone radio testing.

The [future implementation notes](EUD_DEFERRED_IMPLEMENTATION108.md) retain
specific evidence requirements for these maps and larger features outside this
cycle. Stored bytes alone are not counted as successful engine behavior.
No original map is rewritten to manufacture a pass. The targeted test108 gates
do not reclassify historical corpus runs or diagnostics as new full-map wins.

All twelve current reports pass their defined scope. The signed ARM64/x86-64 APK
retains the previous certificate and passes 16 KiB alignment checks. Archive
verification reconstructs the native source, preserves all 1,987 historical
validation files and confirms that the 107 earlier maps are unchanged; the two
new CC0 regressions bring the separate pack to 109 maps. Use test108 on every
multiplayer device.
