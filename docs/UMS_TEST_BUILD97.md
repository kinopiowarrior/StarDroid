# StarDroid 1.1.1 UMS test97

Test97 extends the supported StarCraft 1.16.1 EUD behavior. It remains a bounded compatibility layer in StarDroid's native engine; it does not execute arbitrary Windows machine code or DLLs.

## Changes

- Protected MPQ loading handles the verified wrapped offsets, encoded sector shifts and block indexes used by community maps. Original archives remain unchanged.
- Terrain and graphics edits now reach the native renderer and minimap, with bounded CV5/VX4/VR4 writes. Classic-mode legacy-location scratch is supported as well as expansion mode. Terrain asset edits do not rebuild the retail cached pathing map.
- Raw technology flags, sight bytes, shield flags and image script IDs retain their authored bit patterns. Native use still checks references that would otherwise access invalid data. Technology flag columns now load with the original planar layout.
- More custom command cards use native build, research, transport, cancellation, morph and spell actions. The UI distinguishes a hidden button from a visible but disabled button. Unknown executable callbacks still produce an explicit compatibility error.
- Scripted AI defenses recruit and produce units in authored order, including very short training and Zerg egg production. Resource guards, emergency expansions and additional race/resource/path branches now run through the native AI. Reservation state survives save/load.
- Map-authored frame intervals drive solo, replay and multiplayer scheduling. A speed change takes effect at the next simulation step. Canonical simulation state stays independent of rendering speed.
- Original replay-roster and room-title data, image filename indexes, camera-tile values, portrait initialization and supported timing fields have bounded native views. The legacy negative timer uses a deterministic virtual clock, not the device's Windows uptime.
- World brightness affects the battlefield palette while logical vision and minimap visibility remain independent. Mixed queue/energy readers can temporarily subtract and restore values without corrupting unit queues.
- Save schema 10 includes the new state, preserves genuine test95/schema 8 and test96/schema 9 save behavior, and decodes unit payloads using the saved DAT flags. Malformed snapshots must fail before changing the live game.

## Map keys

**Map keys** is a touch keyboard for controls authored by an EUD map, such as W, Q, arrows or function keys. The map decides what each key does; StarDroid does not assign a universal action to those buttons.

Tap for a short key pulse. Long-press to hold a key; tap a held key to release it. **Release all** clears held input. **All keys** exposes keys that automatic map scanning did not detect. **Message** sends chat through the map's normal input stream, including maps that use chat commands. These inputs are ordered with game actions and recorded in replays.

## Community map coverage

The corpus contains 19 original map files: the five supplied maps, five recovered community originals, and nine additional files across eight new families. Fifteen files passed their declared bounded gameplay profiles: all five supplied maps and ten internet maps. Four internet maps remain blocked. The passing matrix covers 42 meaningful runs, 77,454 exact replay frames and 71 human viewpoints. Larva and Maze preserve their multiplayer controller roles; Survive explicitly prohibits solo play, and its rejected solo attempt receives no gameplay credit. See [the source manifest](../tests/eud_maps97_sources.json) and [the corpus notes](EUD_INTERNET_CORPUS97.md) for exact hashes and source links. Downloaded maps and game archives are external test inputs, not new bundled APK content.

The five supplied maps passed all 15 requested profiles: multiplayer simulation, solo simulation, and three human viewpoints. The main runs reach 6,000 frames, except Potatos solo, which reaches its authored defeat at frame 3,054. Every main run verifies native save continuation and frame-by-frame replay. See [the original-five report](../validation/eud-original5-97.json).

See [the complete map-results table](EUD_CORPUS_RESULTS97.md). Final community results are recorded in `validation/eud-corpus97.json` and the release receipt. Diagnostic probes are not counted as gameplay passes. A gameplay check includes normal native input after the authored setup, actual movement or authored waves, native save continuation and exact replay comparison. These are bounded checks, not completed winning playthroughs.

## Build and validation

Android, simulation, replay and Nearby build: **97**. Room protocol: **70**. Save schema: **10**. All multiplayer devices must use test97. The APK retains the existing signing identity.

The release process reconstructs the engine and generated entry points from the source patch, rebuilds ARM64 and x86-64 libraries, compiles Java and Android resources, and checks JNI exports, signing, ZIP integrity and 16 KiB library alignment. Final receipts record the exact tested source and input hashes. Development reports are separately named and do not substitute for a final pass.

These are host simulation, rendering, Java transport and package tests. No physical Android or two-phone radio test was performed.

## Remaining boundaries

God Tower Defense4 remains blocked on its host-name read. God Tower Defense5 and Personal Wall Defense reach unresolved literal zero-address conditions. Korean Zombie Invasion overlaps stock command-card records and fails the current validation. See [the startup diagnosis](EUD_STARTUP_GUARDS97.md) and [the command-card diagnosis](../validation/eud-zombie97-boundary.json). These maps are not counted as passing.

Unknown memory regions and callbacks remain unsupported. Classic unit-pool addressing retains its documented bounds. The virtual timer advances by 42 ms per simulation frame, so maps that depend on real Windows uptime or pause-time passage may behave differently. AI resource clustering and scheduling use the native engine's bounded managers. A malformed authored Potatos transport wireframe still falls back to the original frame while retaining its raw EUD bytes.

Private signing material, game archives, executables and external map archives are excluded from the source ZIP and APK.
