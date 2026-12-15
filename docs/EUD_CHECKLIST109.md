# Broad EUD compatibility checklist — test109

Target: useful shared EUD behavior with unchanged original community maps.
This is a bounded implementation checklist, not a percentage of every possible
EUD program. Keys Movement and Bounce Ball are skipped in this cycle at the
user's request.

## Completed this cycle

- [x] Add the bounded 64-bit wireframe resource layout and verify Universe's original initialization, controls, save and replay.
- [x] Correct selected AI-script entry validation and add the bounded debug message/jump command.
- [x] Add the infestation-result data column and verify its native effect.
- [x] Expose bounded resident image data, owned-resource alias remapping, verified DAT padding and the fixed game-speed field.
- [x] Support partial pointer readers through a lower repulsion allocation; preserve old-save addresses.
- [x] Add default-off recovery for safely skippable unsupported operations.
- [x] Carry both options through the popup, host settings, saves, replay and synchronized hashes.
- [x] Add bounded manual control-group memory and connect it to ordinary recall; verify UnderTower's menus and tutorial skip.
- [x] Assess all seven new originals under both timing profiles and solo/authored multiplayer, keeping failures explicit.
- [x] Recheck ordinary UMS, map classification and the options popup against the final engine.
- [x] Verify genuine test102–108 save migration and current/mixed-build protocol behavior.
- [x] Build/sign both Android ABIs and reconstruct the source.

## Original-map results

| Map | Verified scope and remaining limit |
| --- | --- |
| Universe | Strict initialization, visible wireframes, movement, save continuation and replay pass with the 64-bit wireframe option. Full playthrough remains unverified. |
| UnderTower | Difficulty/speed menus, tutorial skipping and authored numbered-group recall pass in both timing profiles, with save/replay and omitted-input controls. Round 1 and tower purchases remain unverified. |
| Survival TowerDefence | Startup and the SCV/Insert help response pass, with save/replay. Completed defense remains unverified. |
| Shogun Total War | Fixed-clan selection, its rewards/teleport, save and replay pass. Random-clan selection and a full match remain unverified. |
| The House | Startup, movement and save/replay pass. The bed interaction remains unverified. |
| Vulture Control | Chooser replacement and driving pass, with save/replay. The enemy-wave route remains unverified. |
| Def Mix 3Turret | The authored first wave creates 300 new Zealots with the expected teleport/text; save/replay pass. Completed defense remains unverified. |
| Team Micro | Native Windows code injection remains unsupported. Recovery skips five operations, then correctly stops at an unsafe boundary. |

Six of the seven new originals clear startup. All 121 maps are included for
use and testing; inclusion does not certify every map or replace a full
playthrough. The new-map assessment uses both timing profiles and solo/authored
multiplayer setups; other human slots are idle.

## Retained previous work

- [x] Movement-control fields and native consumers; synchronized mouse input.
- [x] Common game/unit fields, including test108's nine writable status timers.
- [x] Bounded graphics, animation and effect support, including sprite selection corrections.
- [x] Disconnect/drop countdowns and ordered removal.
- [x] Terrain semantics investigated: live local queries update; raw writes do not rebuild the separate path-region graph.
- [x] Allied/selected chat recipients and bounded map-authored replay controls.
- [x] Capture-the-flag lifecycle with authored scoring.
- [x] Protected string tables, text/sound ID widths, briefing/on-screen text and Korean decoding.
- [x] EUD popup, map-text language, ordinary-map hiding and local preference retention.

These capabilities regroup earlier work. The previous nine-item task list
remains seven implemented areas, one
resolved terrain-semantics investigation and the skipped Keys Movement case.
New work expands shared areas rather than manufacturing a new completion
percentage.

## Open or outside this cycle

- [ ] Keys Movement's obstructed multiplayer upward sequence — skipped by request.
- [ ] Bounce Ball's actual ball-control acceptance — skipped by request.
- [ ] Complete winning playthroughs of supported originals.
- [ ] UnderTower's first round and tower purchases, House's bed interaction, and Vulture Control's enemy-wave route.
- [ ] Physical Android controls and multi-phone radio testing.
- [ ] Arbitrary Windows machine code/DLL execution, native UI callbacks and unbounded client layouts — outside the current target.

For Universe, select **EUD options → 64-bit wireframes** before starting.
**Continue after EUD errors** is optional and off by default; some fatal errors
still stop the map. The host controls these settings, and saved matches retain
them. Use test109 on every multiplayer device.

Detailed evidence is included in the supplied source archive:
`docs/UMS_TEST_BUILD109.md`, `docs/EUD_UPLOADED109.md`,
`docs/EUD_HOTKEYS109.md`, `docs/EUD_DEFERRED_IMPLEMENTATION109.md`,
and the current reports under `validation/`. The delivered-byte audit is
recorded separately in `independent-archive-audit109.json`.
Recovery-only survival is not strict compatibility. Stored bytes alone are not
counted as successful engine behavior.
