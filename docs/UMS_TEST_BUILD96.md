# StarDroid 1.1.1 UMS test96

Test96 extends 1.16.1 EUD compatibility. All five supplied maps pass the bounded gameplay checks below on their original, unchanged archives. This is not complete EUD emulation or a completed winning playthrough of each map.

## Original map results

Primary game data uses the supplied 1.16.1 patch archive. Every map passed solo and multiplayer simulation, native save continuation, frame-by-frame replay, and independent runs from all three human viewpoints.

| Original map | Multiplayer frames | Solo frames | Verified gameplay |
| --- | ---: | ---: | --- |
| Potatos Defense EUD | 6,000 | 3,054; authored defeat | Normal EASY chooser; 100 multiplayer / 50 solo enemy spawns |
| Data Rescue | 6,000 | 6,000 | Ordinary movement; 14 enemy spawns; AI continues without errors |
| Operation Blackout | 6,000 | 6,000 | Ordinary movement; 27 enemy spawns |
| Training | 6,000 | 6,000 | Ordinary movement; 22 enemy spawns; original chat detector responds |
| Wild Jungler | 6,000 | 6,000 | Ordinary movement; 75 enemy spawns |

Viewpoint comparisons cover 1,200 frames per human slot. The other human peers remain idle. The alternate previously imported patch also passes separate 1,200-frame checks for all five maps, with saves and replays. The two original ZIP packs pass production importer checks for all five maps, both solo and multiplayer, completion, deduplication and preservation of the original archive bytes.

See [the authoritative map report](../validation/eud-maps96.json), its component reports/logs, and [the import report](../validation/eud-packs96.json). Earlier diagnostic probes found blockers and are not counted as gameplay passes. The five supplied maps are test inputs, not newly bundled APK assets.

## Changes

- Preserves exact technology bytes used by protected bootstrap code; implements canonical error text and the allocation failure used for locale detection.
- Reads original CV5/VX4/VR4 terrain bytes and supports bounded legacy-location scratch memory in expansion mode.
- Applies wireframe, construction-image, signed addon-placement, sprite/image DAT and supported unit-information callback edits through the native renderer and simulation. Potatos contains an invalid transport-frame edit: its raw bytes remain readable, and displaying that frame falls back to original artwork instead of stopping the map.
- Loads replacement stat text, including larger tables and relocated pointers, for live unit/technology/upgrade labels.
- Runs edited/replaced AI bytecode through the native interpreter. Implements the verified inert opcode 74 operand and player-global defense composition lists, append limits and paired category clears.
- Resolves live STR text in the same trigger pass. All 13 text rows, clears and expiry deadlines refresh from native state, including transmission captions and status text.
- Sends EUD chat as ordered game input and records it in replays. On touch devices, use **Map keys → Message**. Physical Enter also opens message input. Lobby names are shared canonical bytes, rather than local “You/Opponent” labels.
- Supports stock command-card aliases and more native conditions/actions: research/upgrades, cargo, repair, Stim, mines, burrow, race-specific construction and authored cancellation slots. Research/upgrades already in progress disappear from every eligible building. Mixed selections and hidden sentinel buttons follow the supported retail behavior.
- Save schema 9 retains the new state, rejects malformed records atomically and loads genuine test95/schema 8 saves. Older ordinary-save support remains.

## Executable reference

The second supplied executable reports 1.16.1.1 and has SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. This exactly matches the independent [1.16.1 reference documented by NiteKat](https://github.com/NiteKat/bw116inputfix/blob/6044b5e605026459ba28b4323cf95a8f4c166f52/README.md). The gateway customization has not changed this executable's bytes relative to that reference. Its numeric tables and instructions were inspected to verify layout and behavior; StarDroid uses its own native engine.

## Build and validation

Android, simulation, replay and Nearby build: **96**. Room protocol: **70**. Save schema: **9**. All multiplayer devices must use test96. Install over the existing app using the matching signing identity.

The source patch reconstructs every prepared engine file and both generated translation units byte-for-byte. ARM64 and x86-64 libraries were rebuilt with NDK r27d/API 26, then all Java/resources were compiled with SDK 35. Package checks cover the existing signing certificate, version96, 49 JNI exports, native library hashes, ZIP integrity and 16 KiB alignment.

Focused and retained checks cover memory safety, VM execution, units, requirements, pools, native input, camera, graphics, text/chat, buttons, AI, saves/replays, ordinary UMS and multi-device Java transport. [The release receipt](../validation/ums-release96.json) records their exact scope and current source hashes. Retained runners may keep a build95 suite label; the release receipt identifies the tested build96 sources. The old original-G4 button suite and complete historical input/UI suite were not rerun because their inputs were unavailable; new focused and original-map checks are recorded separately.

## Remaining boundaries

Unknown memory regions/callbacks and arbitrary x86/DLL execution remain unsupported. EUD unit addressing retains the classic pool layout. Persistent terrain-data mutation and classic-mode legacy scratch are outside this addition. Text deadlines use a deterministic 42 ms simulation clock; player-name bytes use bounded UTF-8. The AI composition-list ABI is exact, but threat-dependent defender selection and production still use the existing native quota manager. The original Eevee archive was unavailable, so no new gameplay pass is claimed for it.

These are host simulation, rendering, Java transport and package checks. No physical Android or two-phone radio test was performed. Game archives, the supplied executables, private signing material and the five supplied map archives are excluded from the delivered source/APK.
