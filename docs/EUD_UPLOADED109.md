# Seven original uploads: test109 assessment

This assessment covers seven new, unchanged user-provided SCX archives. Their filenames, original titles/descriptions, provenance IDs, exact sizes and SHA-256 hashes are recorded in `tests/eud_uploaded109_sources.json`. All seven activate actual native EUD execution; none is classified as ordinary UMS merely because of its filename. No original map is rewritten to make a test pass. Map authorship is retained; inclusion is not a license reassignment or a compatibility claim.

The current candidate results are `validation/eud-uploaded109.json`. Its `passed` / `assessmentPassed` fields certify completion and integrity of the assessment, including retained map failures. They do **not** certify that all seven maps are compatible. Read `allMapsCompatible`, individual outcomes and the control evidence. Recovery-mode continuation is not a compatibility pass.

## Current test109 results

The final frozen candidate, including the manual hotkey and UI/network changes, completed **28 strict contexts, one targeted recovery context, and four additional control contexts**. Sources, binary and original inputs remained unchanged. Native classification is **7 EUD / 0 ordinary UMS**. The canonical report SHA-256 is `9e8d8f1aeb37b8d5211e3f55eb7951826d48ac1a73b6b41dfb282bbc26085ff9`; executable SHA-256 is `c85f1e28cddd46b878ad95de76d90cec072be6cc29338b2b9ca941a467f44d90`.

| Original map | Current strict result | Authored input and remaining limits |
| --- | --- | --- |
| UnderTowerDefence C2Fix2 | Both profiles and lobby setups reach 1,200 frames without a compatibility fault | Live difficulty menu is visible in canonical text. It asks Q/Easy, W/Normal, E/Hard, R/Nightmare before tutorial Y/N. This suite's N-only attempt cannot pass that initial menu and receives no compatibility credit. Menu completion, tutorial skip, and actual UI group-1 recall are assessed separately in `validation/eud-undertower109.json`; Round 1 remains unverified. |
| Survival EUD TowerDefence 5.0 | Authored multiplayer reaches 1,200 frames in both profiles; closed-slot solo reaches map-authored defeat at frame 48 | Original SCV selection and Insert press/release produce the unique builder help text. Checkpoint 480→960 and every-frame replay through 1,200 pass. Tower construction and completed defense are not verified. |
| Team Micro Wrgame EUD | Both profiles and both lobby setups stop at frame 2, write `0x005A49DC` | Original x86 injection remains outside the target. Recovery skips 5 operations, then correctly stops at a persistent write to read-only data, `0x005A49EC`, frame 2. Last recovered kind is 7 at `0x006BB7CC`. Recovery is not compatibility. |
| Shogun Total War | Authored multiplayer reaches 1,200 frames with the first clan selection verified in both profiles | Original marker transfer, Civilian teleport and 500-mineral award pass; checkpoint 480→960 and exact replay pass. Solo's frame-2 no-opponent victory and checkpoint 1→2/replay are separately verified. No winning playthrough is claimed. |
| The House 1.27v ReFix | Both profiles and lobby setups reach 1,200 frames without a compatibility fault | First-room movement and checkpoint 800→1,120 / full replay pass. The attempted bed investigation is **unverified**: no bed text or consumed Marine was observed. The target lies in original furniture; idle peers also obstruct movement. The harness's center-inside-location flag differs from Bring's bounding-box overlap and does not prove a native pathfinding or command bug. |
| Vulture Control New | Both profiles and lobby setups reach 1,200 frames with authored chooser replacement and ordinary driving verified | Checkpoint 480→960 and exact replay pass. The first-choice P7 Zealot wave remains unverified (observed count 0). No complete wave/defense claim. |
| Def Mix 3Turret | Both profiles and lobby setups reach 1,200 frames without a compatibility fault | Targeted Classic multiplayer starts the original first wave: **300 newly created P8 Zealots**, plus one transferred marker (peak 301), Zeratul teleport and start text all verified. Checkpoint 124→480 and exact replay through 1,200 pass. No completed defense is claimed. |

The four baseline startup blockers now cleared are UnderTower, Survival, House and DefMix. The relevant changes model missing unit data, bounded DAT padding, resident GRP aliases and fastest-speed requests, and use a canonical repulse-memory layout that the original House allocator can address. They do not execute arbitrary native code. Full details and lower-level feature checks are separate from this original-map assessment.

## Reproducible current-candidate check

```sh
python3 tests/run_eud_uploaded109.py --data /path/to/game-data --maps /path/to/Maps --compile-lock /path/to/shared/compile109.lock
```

The runner compiles the current native sources, binds the complete native/engine/vendor source closure and its manifest, hashes the resulting binary and original inputs, and rejects changed sources or map bytes. `--skip-build` requires an exactly matching binary/source receipt. Both timing profiles (Classic=1, Modern=2) are checked in closed-slot solo and authored-human multiplayer setups. For each strictly failing original, one additional authored-multiplayer Classic run enables recovery for up to 240 frames, recording the skipped-operation count, last recovery kind/address, and any remaining fatal boundary. These targeted runs never increment compatibility results. Other human slots are idle, not bots. Multiplayer here verifies the deterministic native command path, not radio or physical-phone networking.

## Baseline diagnosis, before test109 changes

The immutable test108 source archive used for the baseline has SHA-256 `67e63108f888de50b191c19b63185f905fc66970eaa490ab32e1585119c55e04`. All 28 baseline contexts were assessed. These are historical diagnostics, not current-build passing receipts.

| Original map | First test108 result |
| --- | --- |
| UnderTowerDefence C2Fix2 | Unsupported read `0x00664980`, frame 2 |
| Survival EUD TowerDefence 5.0 | Unsupported read `0x0051D6E4`, frame 2 |
| Team Micro Wrgame EUD | Unsupported write `0x005A49DC`, frame 2 |
| Shogun Total War | Multiplayer reaches 1,200 frames; solo declares victory at frame 2 because opponents are absent |
| The House 1.27v ReFix | Unsupported write `0x2058A360`, frame 2 |
| Vulture Control New | Solo and multiplayer reach 1,200 frames |
| Def Mix 3Turret | Unsupported read `0x00661514`, frame 2 |

The five first errors occur in both timing profiles and both lobby setups. The first House trigger uses a Current Player value of `0x07ffffff` and attempts a bulk zero-fill, not an ordinary CUnit field write. Its description explicitly identifies a Remastered GRP version. Team Micro writes packed x86 instruction bytes and native function calls; arbitrary native code execution is outside this target.

## Meaningful input and persistence checks

Shogun multiplayer uses its original P1 Civilian, issuing an ordinary selection and Move into the first clan chooser at live location 2. The map must transfer its clan marker (unit 196), teleport the Civilian into original home location 20, and award at least 500 minerals. This tests the authored selection effect, not just movement. The inaccessible random-choice route is not used as evidence. Solo's frame-2 no-opponent victory is checked separately, including checkpoint frame 1 to terminal frame 2 and replay; that terminal route is not counted as a gameplay pass.

Vulture uses its original P1 Civilian and original location 2. The map must remove the chooser and replace the old P1 Raynor Vulture with a new unit ID. A subsequent ordinary Move must actually displace that Vulture. The test records P7 Zealots but does not claim a completed enemy wave: the tested choice's separate P7 Bring trigger has not produced its Zealot wave in the baseline. This remains a coverage gap.

House has a targeted first-room investigation route based on its original instructions and triggers. After the introduction, the Civilian moves to live bed location 22 and an original P1 Barracks receives a Marine training command. A positive claim requires the original wooden-bed text (string 107) and consumption of the trained Marine. The test does not move units directly, alter locations, inject resources, or edit triggers. An original blocked route remains unverified. Its checkpoint interval is frame 800 to 1,120.

DefMix has a targeted first-wave route: move the original Zeratul (type 75) into live location 21. Original trigger 612 teleports it to location 22, creates exactly 300 P8 Zealots across six spawn locations, transfers a pre-existing marker, and displays string 52. The test distinguishes newly created unit IDs from transferred markers and checks the start text and teleport. Its checkpoint starts at frame 124, after the command, and compares frame 480 (or an earlier authored terminal). It is not a completed tower-defense game.

Survival TowerDefence has a targeted original help control. Trigger 716 requires selected unit type 7 (SCV) and the Insert-key byte, then displays string 201. The test selects the authored Builder SCV, presses/releases Insert through the normal synchronized input path, and requires the unique builder-help headings in canonical on-screen text. It proves authored UI/text response and persistence, not tower construction or completed defense. Native game framebuffer captures do not include Android host text overlays.

Long focused runs require exact checkpoint continuation from frame 480 to 960, exact every-frame replay parity through frame 1,200, and the same complete serialized world at replay end. Renderer calls must not mutate simulation state and must not require wireframe fallback diagnostics. These checks do not constitute a full winning map playthrough.

UnderTower's own text explicitly prohibits single-player and asks for UDP/Battle.net; a solo rejection must not be confused with a new engine compatibility failure. Its separate six-context gate covers the original difficulty/speed menus, N tutorial skip, and actual UI-to-native group-1 recall, with idle and Q-only controls. Round 1 and custom tower purchase/queue gameplay remain unverified, so these bounded menu/control results do not establish broad playability.
