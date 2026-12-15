# StarDroid 1.9.44 · normal Android build 225

This private build addresses the 60 cases in [the build 224 audit](StarDroid-1.9.43-follow-up-audit.md). The numbers below refer to the individual examples there. Further edge cases identified during the build 225 audit are tracked separately.

## Combat and orders · #305–316

- Corrected computer responses to missed attacks, Interceptors and long pursuits away from a guard post. Construction cancellation checks use the state before damage and distinguish allied attacks, misses, illusions and Plague.
- Kept unit references for Patrol, Storm and Plague, and kept the building type for Attack through fog. Restored the attack, gathering, repair and spell cursor checks covered by the earlier audit. Enemy and ground clicks have distinct behavior.
- Rechecked energy at confirmation and corrected feedback for invalid targets, including visible gas sites and non-Terran repair attempts.

## Campaign and AI · #317–337

- Preserved unfinished Zerg morphs across trigger moves. Adjusted rescue and death-frame handling, cargo ownership and unit counts for location triggers.
- Corrected attack schedules, region reservations, engaged-unit handling, Rush checks and the timing of Quick Attack and Wait Finish Attack.
- Updated worker and resource guarding, allied reservations, town mineral references and persistent defense state.
- Fixed zero-length captions, long briefing scroll timing and replacement of longer transmission portraits. Updated the score tabs, resource spending, elapsed time at different speeds and the hour display.

## Sound and feedback · #338–347

- Kept campaign dialogue in focus during attack warnings. Adjusted egg completion timing, twin births, spell spawns and rescues so unrelated events remain audible.
- Used elapsed time for selection and attack warning intervals. Corrected overlap between menu clicks, the volume of a cue already playing and sound reset at the results screen.

## HUD and effects · #348–364

- Corrected morph health labels and zero maximum HP. Restored active production during power loss and in replays. Updated passenger Parasite markers, hallucinated supply, incomplete gas structures, mine armor and kill counts.
- Updated moving hit indicators, small and large minimap footprints, sub-tile positions, local drawing priority and recorded replay colors. Restored the imported 20-frame ping artwork, tile-centered placement and 100 ms frame timing.
- Restored portrait speech on disabled-unit selection.

## Installation and checks

The signed APK supports ARM64 and x86-64. Use matching build 225 clients for multiplayer. Save schema 40 and the replay reader preserve earlier simulation rules when resuming older data. This was tested with saves and recordings from builds 224 and 225. Keep a backup before overwriting an older save.

All 11 host suites passed with no skipped suites. These included 406 targeted checks, 325 combat checks, 216 campaign trigger checks, 235 HUD checks, 12 presentation cases and 1,066 effects assertions. All 64 campaign starts reached 600 frames. Two extended checks reached 1,600. The Classic Nexus passed five frames across eight tilesets on both the CPU and Mesa software GPU paths. The save and replay checksums matched at frames 300, 450 and 600.

See the [validation record](../validation/retail-regressions225.json) and [build instructions](archive/BUILD-1.9.44.txt). The tests exercised production engine and Java code on Linux with imported data and selected original PC routines. They did not play full missions, run a full Windows client or test a physical Android device. Game archives and signing keys are excluded.
