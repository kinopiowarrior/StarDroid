# Final broad EUD pass — test110

This cycle adds shared engine behavior and separately corrects terrain/placement
and ordinary UMS trigger behavior. It does not claim to emulate every EUD
program. Original community maps remain unchanged.

## Current implementation and validation

- [x] 28 additional queued gameplay commands: production, morphing, technology,
  upgrades, transport and mode controls, alliances and shared vision.
- [x] Three verified writable unit status flags with actual native consumers.
- [x] Pending-death visibility in ordinary UMS Bring conditions.
- [x] Verified newer terrain definitions across seven expanded tilesets, with
  classic imported artwork, consistent previews and bounded fallback behavior.
- [x] Poker's five card controls and a real Scarab-driven card exchange, with
  omitted-input controls, save continuation and exact replay.
- [x] Vulture's first wave and UnderTower's first round through original inputs.
- [x] Retained ordinary UMS, current options/detection, previous-build save
  migration, multiplayer compatibility and source reconstruction.
- [x] Signed Android APK, matching source and separate test-map pack.

## Scope retained for later

Keys Movement and Bounce Ball remain skipped as requested. Arbitrary Windows
machine code/DLLs, native callbacks, arbitrary allocator/graphics pointers and
independent per-client execution remain outside this cycle. Further bounded
APIs still need a demonstrated contract and a native consumer; a writable byte
alone is not a completed feature.

Full winning playthroughs, physical Android input and multi-phone radio testing
are separate from host-native acceptance. Startup results do not certify those
areas. The final build guide records the precise tested interactions and any
remaining unsupported helper behavior.


## Verified original-map scope

| Original | Current acceptance |
| --- | --- |
| Poker Defense 7.1 | Five visible card controls, real Scarab-driven first-card exchange, omitted-input control, save continuation and exact replay; both timing profiles. |
| Vulture Control | Original chooser and driving, first 60-Zealot wave, save continuation and exact replay; both timing profiles. |
| UnderTower | Original menus, Round 1 and actual P7 enemies, save continuation and exact replay; both timing profiles. Tower purchases and a full win remain unverified. |
| The House | Bed investigation through an ordinary approach around the furniture and the authored training action; bed text, save continuation and exact replay in both timing profiles. |

All 121 earlier test-map payloads remain unchanged. Poker and ten original CC0
regression fixtures bring the separate pack to 132 maps (36 community originals,
96 regressions). Inclusion is not full-map certification.

The exact remaining queued-command and helper limits are in
[EUD_COMMANDS110.md](EUD_COMMANDS110.md) and
[EUD_FLAGS110.md](EUD_FLAGS110.md). Terrain artwork approximations, activation
rules, custom-asset limits and affected old saves are in
[TERRAIN110.md](TERRAIN110.md). Start a fresh Poker match for the fixed controls.


The 15 required current reports pass. The Android build retains the previous
signing identity, includes ARM64 and x86-64 libraries, and passes version/SDK
and 16 KiB-alignment checks. Source reconstruction and independent archive
verification are separate release checks. The supplied source retains the
historical evidence without presenting it as newly rerun coverage.
