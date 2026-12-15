# StarDroid 1.7.2

Remastered menus and briefings fit within the screen, with consistent panels and text. Main menu animations stay in HD while loading. The Terran hover animation uses its correct position; the Zerg glow fits the crystal while preserving the animated background. Briefing headings use the regular font and fit their frame.

HD portraits use each race's authored window and the video's original proportions. The console opening and portrait border now line up, preventing clipping and distortion. Classic graphics and the other HUD touch areas stay unchanged.

Campaign splash artwork keeps a consistent size through captions and transitions.

Smart taps now check the target's current alliance before forcing an attack. Neutral and rescue buildings use the normal contextual command, including in campaign missions. Explicit Attack and ground attack-move still work. This changes input classification; simulation, triggers and mission alliances remain unchanged.

Install over the previous release. Existing saves, settings and graphics imports stay compatible. No re-import is needed. Android version code is **134**, for ARM64 and x86-64. Engine/replay 123, Nearby 123, Room 86 and save schema 22 remain unchanged.

## Validation scope

Current source-bound checks are listed in [VALIDATION.md](archive/VALIDATION.md) and `NATIVE-BUILD.json`. They cover real imported menu, portrait and story artwork; neutral commands in actual campaign maps; retained CPU/GPU rendering, cache release, replay and network behavior; and both Android native ABIs.

Visual and lifecycle checks use documented host adapters. GLES tests run on Mesa software rendering. Physical Android display, input, driver behavior and performance remain untested. The supplied Terran idle animation has lower resolution than its hover animation; the original imported files are preserved.

Game data, captured artwork and private signing keys are excluded from the source archive. Historical reports retain their original scope.
