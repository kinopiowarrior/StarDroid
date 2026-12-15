# StarDroid 1.1.1 UMS test98

Test98 extends the shared StarCraft 1.16.1 EUD compatibility layer. Maps run through the same memory views, trigger VM and native engine; there are no map-name exceptions to make the tested maps pass. This is partial emulation of supported game behavior, not execution of arbitrary Windows x86 code or DLLs.

## Changes

- Map-authored `iscript.bin` replacements now execute original animation bytecode through the native animation effects. Existing image cursors and headers survive a table replacement; newly authored script IDs, calls, returns, waits and branches are supported. Bounded reads, instruction limits and recursive-image limits prevent invalid scripts from overrunning native memory. Reverting written bytes preserves the image's raw execution state.
- Custom command cards preserve overlapping or temporarily incomplete records until the native UI consumes them. Hidden rows and sentinel positions follow original traversal rules. Touch, keyboard and Escape refresh the active card before dispatch. Added requirements and native Carrier, Reaver, suicide-attack and Nydus-placement actions increase callback identity coverage to 64 of 67 requirements and 56 of 60 actions. This count is an identity inventory, not proof of every possible game state.
- EUD host-name reads use the authoritative room host even when that player moves slots. Replay headers distinguish the host name from the room title, and playback restores those original values. Bounded UTF-8 names and adjacent map-title bytes remain deterministic across viewpoints.
- Replay admission follows the map loader's effective final dimensions and terrain overlays. Protected maps can contain discarded dimension records, padded dimension data, and short or odd terrain overlays; final allocation bounds and declared-section truncation checks remain enforced.
- Save schema 11 persists the original host and mutable animation bytes, headers, cursors and waits. Invalid snapshots fail before changing the live world. The exact original animation asset participates in the new save identity; older save schemas retain their historical asset signatures.

See [animation implementation](EUD_ISCRIPT98.md), [command cards](EUD_BUTTONS98.md), and [host identity](EUD_HOST98.md) for technical scope and focused evidence.

## Maps to download and import

`StarDroid-EUD-test-maps98.zip` is a separate download containing all **19 original tested maps**. The original contents are unchanged; the ZIP includes readable filenames, source links, checksums and the final results. These maps are not added to the APK or source ZIP. Import the ZIP using the game's map importer, then select **Use Map Settings**. Maps requiring multiple humans keep their authored controller roles.

The complete required matrix passed for **15 of 19 map files**, including all five supplied maps. Passing runs cover **44 individual mode checks**, **78 human viewpoints**, and **78,654 exact replay frames**. Each main gameplay profile requires normal movement or authored waves, saved continuation, and frame-by-frame replay. Other human peers remain idle. These checks are not completed winning playthroughs.

See [map results](EUD_CORPUS_RESULTS98.md), [source manifest](../tests/eud_maps98_sources.json), and [machine-readable corpus](../validation/eud-corpus98.json). Failed maps retain their failure results and are included in the download for comparison.

Zombie Invasion passes its multiplayer movement/save/replay run and all seven human viewpoints. The default P1-only solo profile closes P8 and reaches an original authored defeat: the map requires P8's Overmind. That solo result remains a failure in the strict corpus tally; it is not counted as a gameplay pass or proof that every possible solo slot arrangement is unsupported.

## Remaining gaps

God Tower Defense4, God Tower Defense5 and Personal Wall Defense reject the timing values exposed by the current native provider. Their authored rejection conditions remain intact. This requires coherent timing/provider compatibility; forcing their checks to pass would hide the mismatch. See [timing diagnosis](EUD_SPEED_GUARDS98.md).

Three replay requirements, three replay actions, and the capture-the-flag placement action remain unsupported. Full flag behavior requires creation, pickup, return, capture and persistent per-unit button state. Unknown memory regions, unsupported callback effects and arbitrary native code remain explicit errors. Animation bytecode support uses the existing native opcode effects and documented bounds.

Existing boundaries remain: terrain asset mutation does not rebuild cached pathfinding regions; the virtual legacy timer uses 42 ms per simulation frame rather than real Windows uptime; AI uses native resource managers; malformed Potatos transport wireframes retain the original-frame fallback.

## Validation and installation

Android/simulation/replay/Nearby build **98**, room protocol **71**, save schema **11**. Use test98 on every multiplayer device. The APK supports ARM64 and x86-64 on Android 8.0+, retains the prior signing identity, and can be installed over the prior build.

The source patch reconstructs the prepared engine and generated entry points byte-for-byte. Both Android architectures are rebuilt and checked for JNI exports, 16 KiB ELF/ZIP alignment, signing and package integrity. Focused animation, command, host and save tests run alongside retained UMS, trigger VM, memory/input and Java network tests. Animation parity compares compiled and raw interpretation every frame, including a five-wave defense through victory.

Genuine schema 8/9/10 saves are checked using immutable earlier exporters. The old schema 8/9 ordinary fixture is already ended at frame 2, so it demonstrates ended-state stability only. Schema 10 ordinary and EUD fixtures exercise actual continuation. Schemas before 11 did not store the original host and migrate from the current authoritative session host.

No physical Android or two-phone radio test, Android Gradle lint, or full-map completion is claimed. `validation/ums-release98.json` records exact final receipts and limitations; development and diagnostic reports are labelled separately.

## Map keys

**Map keys** is the touch keyboard for controls authored by an EUD map. The map assigns the meaning of W, Q, arrows, function keys and other keys. Tap for a pulse, long-press to hold, tap again to release, or use **Release all**. **All keys** exposes keys not detected automatically; **Message** sends normal map chat input. These inputs are ordered with game actions and recorded in replays.
