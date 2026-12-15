# Use Map Settings test build 90

StarDroid 1.1.1 UMS test 90 continues the supplied build 89. Install the signed APK over the existing app. This is a compatibility test build, not a declaration that every custom scenario works.

## Requested fixes

| Feature | What changed |
|---|---|
| Custom unit names | The engine already read UNIS/UNIx names, but the Android HUD replaced them with default names. Selected units, cargo and production hints now use the map's decoded strings. Embedded line/tab controls cannot corrupt the command-card fields. |
| Lights and stacking | Shared-vision ON and OFF scripts now use symmetric built-in handling. Turning off self vision hides owned units normally while preserving control-group recall. Explored dark tiles permit the ordinary worker construction path used by stacking maps; restoring light restores normal occupancy checks. |
| Text refresh | Eleven logical display lines retain the newest output. Blank lines and formfeed refresh correctly; empty objectives clear old objectives. Corrected text lifetime, invisible text, alignment and color handling. |
| Carrier attack highlight | Carrier, Gantrithor, Reaver and Warbringer combat orders light Attack. Move, Stop and Hold orders retain their own highlights. Verified during actual fighter launch and damage, including save/load. |

Classic map names are scenario settings. This build does not invent a Rename Unit trigger or implement EUD memory-based renaming.

## Additional fixes

- Kill Unit At selects matching transported passengers rather than destroying their transport; affected counts are applied per player.
- Move, Give, hit-point, energy, shield, doodad and hangar actions match the unit itself instead of accidentally matching its cargo.
- Invincibility and Remove Unit At handle transported units and location elevation correctly. Naturally invincible units and hallucination exclusions retain their intended protection.
- Nonstandard player color numbers no longer index beyond the renderer's palette. They use the owning player's normal color as a safe visual fallback; raw scenario values remain unchanged. This does not reproduce old executable-memory color tricks.
- Building occupancy at map edges is clipped to the actual terrain rectangle, avoiding out-of-bounds tile writes. Ordinary unplaceable units may still be discarded by the existing placement rules.
- Maps with invalid extended unit owners now give an explicit unsupported-feature explanation.

## Maps and test scope

Build 89 recorded 13 downloaded maps: 12 classic scenarios with bounded runtime checks and one EUD rejection case. Three community scenarios were bundled.

This build adds a corpus of **42 distinct community maps**, with no hash overlap with those 13. The corpus includes custom names in 35 maps, vision-off scripts in 19, preserved text displays in 23 and placed carriers in seven. These counts describe map data, not completed gameplay routes. Exact names, pinned sources, hashes and reproduction commands are in [UMS_CORPUS90.md](UMS_CORPUS90.md).

Forty of the additional maps passed bounded native simulation/render/save checks. Two variants require unsupported extended-player behavior: `Desert Strike v0,996.scx` (owner 254) and `5-Way Stacked v6.scx` (owner 160). They are tested as explicit rejections, not claimed playable. Some scenarios finish early or wait for human choices. Selected multiplayer-only maps were also run with human slots held idle; this is not a multiplayer playthrough.

The APK contains **five maps**: the original three CC BY 4.0 community maps and two new CC0 feature labs. The external 42-map corpus is not bundled; its redistribution permission was not established. Run the included source download script to reproduce the corpus locally.

Open Custom Game, select **Use Map Settings**, then choose **StarDroid UMS Names Text Carrier Lab** or **StarDroid UMS Lights Stacking Lab**. See [feature-lab instructions](UMS_FEATURE_LABS90.md). The labs use normal commands and triggers, including real Interceptor damage and ordinary stacked construction.

## Compatibility and limitations

All nearby players must use this build. Simulation/replay version is **89** and room compatibility is **65**. Earlier StarDroid replay footers are rejected rather than played with changed simulation rules. Save schema remains **5** because no stored fields changed; older supported saves continue under the new rules, not a promise of identical old-build behavior.

EUD memory triggers and extended player-owner memory tricks remain unsupported. Full winning playthroughs of the community corpus and original-engine equivalence are not established. Validation uses the production native engine with caller-owned game archives, Java desktop harnesses, socket tests and rendered UI checks. No physical Android installation, touch/audio session or two-phone radio test was performed here.

Build 90 uses Android SDK/NDK tools for both ARM64 and x86-64. The offline packaging path compiles Java and DEX and verifies APK metadata, signature and 16 KB ZIP alignment. Android Gradle lint was not run in this environment. Current evidence is recorded in the build-90 files under `validation/`; build-89 reports remain historical.
