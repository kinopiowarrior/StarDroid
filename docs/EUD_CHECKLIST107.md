# Broad EUD compatibility checklist — test107

Target: common classic EUD maps, with shared engine behavior and unchanged
original maps. Larger features are documented for later implementation.

## Previous nine work items

- [x] Movement-control memory and its native consumers (test105).
- [x] Synchronized mouse position, capture and buttons (test105).
- [x] Common game/unit memory fields with verified consumers (test105).
- [x] Bounded classic graphics and retained animation/effect checks (test105).
- [ ] Keys Movement's obstructed multiplayer upward sequence.
- [x] Disconnect/drop countdowns and ordered player removal (test105).
- [x] Terrain/path semantics investigated: local terrain queries update;
  separate path-region graphs are not automatically rebuilt by raw writes.
- [x] Allied/selected chat recipients and map-authored replay controls (test105).
- [x] UMS/EUD capture-the-flag lifecycle with map-authored scoring (test105).

This is seven implemented items, one resolved terrain-semantics investigation
and one unfinished movement case. It is not a percentage of all possible EUDs.

## Retained text work

- [x] Protected STR/STRx table handling, classic string-ID widths, unsigned
  text/sound bridge and actual audio consumers (test106).
- [x] Explicit legacy Korean map-text decoding with UTF-8 priority (test106).
- [x] Single Dark Defense normal start, first wave, messages, saved continuation
  and exact replay under Classic/Modern, solo/multiplayer (test106).

## Current work

- [x] Replace the thumbnail profile switch with an EUD options popup.
- [x] Move map-text language out of App Options while retaining the saved value.
- [x] Hide EUD controls for confidently ordinary maps; leave uncertain maps
  accessible and provide ordinary-map text language through the map-info popup.
- [x] Validate popup interaction, rendered layout and metadata refresh.
- [x] Validate pre-launch classification against native admission and maps.
- [x] Record unresolved Keys and larger future implementation requirements.
- [x] Record the focused Bounce placement diagnosis and future acceptance.
- [x] Run current-source text, protocol and genuine-save upgrade checks.
- [x] Build and verify both Android ABIs, signing and 16 KiB alignment.
- [x] Verify source reconstruction and preserve all 107 existing maps unchanged.
- [x] Prepare APK, source ZIP, maps ZIP and this checklist for delivery.

## Remaining map and device work

- [ ] Keys Movement obstructed multiplayer W control.
- [ ] Bounce Ball actual ball-control acceptance.
- [ ] Complete winning playthroughs of supported maps.
- [ ] Physical Android controls and multi-phone radio testing.

Universe remains unsupported. The [future implementation notes](EUD_DEFERRED_IMPLEMENTATION107.md)
separate missing reference evidence from features outside the current target.
No original map is patched to turn a failed control into a compatibility pass.

All six current reports pass their defined checks. The popup gate covers 902
checks and 16 rendered captures; the detection gate checks all 107 retained
maps and two bundled ordinary maps. Fifteen genuine older-save cases pass.
Bounce's report verifies a reproducible failure and keeps map compatibility
false. No fresh complete gameplay corpus or full map wins are claimed.
