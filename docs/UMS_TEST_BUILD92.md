# UMS and interface test build 92

StarDroid 1.1.1 UMS test 92 continues build 91. Install the signed APK over the existing app; its signing identity is unchanged. This remains a compatibility test build.

## Map selection and importing

Solo custom, multiplayer setup, and the multiplayer lobby share the themed, translucent map-information popup. Tap the thumbnail or Map information to see the enlarged, aspect-correct minimap and scrollable description. Descriptions stay out of the main selection screen. Long titles, descriptions, compatibility notices, and preview failures are bounded within the popup.

Map and ZIP imports now stay on map selection with a themed progress/result popup. The worker reports file and map progress, finishes independently of Activity callbacks, and reconnects after Activity recreation. Completion, empty packs, unreadable files, invalid maps, and partial successes reach a terminal result instead of leaving a stale reading message. Close, Back, Escape, and Enter dismiss finished results. The bundled-map credits button and modal are removed; license files and the five existing UMS test maps remain.

Western bullets, ellipses, and other Windows-1252 punctuation now use the existing styled Unicode fallback instead of incorrect native-font placeholder glyphs. ASCII, Latin-1 accents, and Russian font mappings retain their existing behavior.

## Gameplay and menus

- Active upgrades are hidden from every building that could research them. Technology already used the player-wide research state; the regression matrix verifies both. A building that is researching or upgrading shows Cancel with its progress, and both cancellation routes work.
- Canceling Zerg construction selects the returned Drone. Ordinary structures already preserve the same unit ID; the Extractor path now replaces the selection and control-group entry with the exact new Drone. Lair/Hive building morph cancellation remains a building, with no invented Drone.
- On both main campaign-selection screens, the race characters appear fully visible at the existing entrance gate, with **no fade-in**. Idle, hover, and disk layers use the same reveal timing. Unrelated menu fades remain intact.
- Custom names are verified for all **228 unit types** through UNIS and UNIx, including resources, beacons, crystals, flags, and other powerups. Their existing implementation already supported the names; this build adds exhaustive coverage rather than a new rename trigger.

## Additional UMS compatibility

- The uploaded Lurker Defense map's 24 valid Ogg Vorbis recordings now play through the native mixer. They were previously sent to the WAV-only decoder. PCM/IMA WAV support remains; incomplete PCM channel frames are rejected safely. See [audio validation and limits](UMS_AUDIO92.md).
- Pause Game ownership is released when its trigger completes; resumed waits, encoded cinematic skip flags, hidden legacy actions 58/59, and the saved CHK action cursor follow the audited behavior. This does not add a new Escape-to-skip input route. See [trigger flow](UMS_FLOW92.md).
- Stock AI `give_money` now independently replenishes minerals and gas below 500. Other unsupported stock AI operations remain explicit failures. See [AI audit](UMS_AI92.md).
- Protected MPQ files can contain false headers before the real archive. The reader validates candidate table spans and uses the actual archive offset, while retaining encryption-key semantics. All 40 downloaded CHKs match the repository's hashes. See [archive handling](UMS_MPQ92.md).
- Existing discarded THG2 sentinels are skipped before validating their unused owner byte. Genuine extended owners remain unsupported. See [sprite records](UMS_SPRITES92.md).
- Path regions are built after all MTXM terrain overlays have been read. WWI Trench Warfare now loads with 1,877 regions and advances with save continuation; the existing 5,000-region limit is unchanged. See [terrain overlays](UMS_REGIONS92.md).

Build 90's lights/stacking, refreshed trigger text, custom names, and carrier Attack highlighting remain included. The exact bundled feature labs were rerun on the combined build, including actual interceptor damage and stacked Pylon construction.

## Maps and validation

Forty additional maps were selected randomly from scmscx.com, without overlap with the previous 55 downloaded maps: **95 distinct downloaded community maps in total**, plus the separately supplied Lurker Defense map. These external test maps are not added to the APK or source archive. The APK still contains five bundled UMS test maps plus the existing Weave map. Provenance, hashes, selection rules, and per-map results are in [the corpus guide](UMS_CORPUS92.md).

The new 40-map run keeps human map slots occupied by idle peers and uses a 6,000-frame ceiling:

| Result | Maps |
| --- | ---: |
| Bounded simulation/render smoke pass | 31 |
| Explicit unsupported EUD-memory rejection | 4 |
| Explicit unsupported extended-player rejection | 3 |
| Remaining AI-script failure | 2 |

Of the 31 runnable cases, 23 reached 6,000 frames and eight ended earlier; 30 verified save continuation. These are unattended checks, not completed human playthroughs. The corpus report deliberately remains failing overall because the two AI gaps are real. The older 42-map corpus was rerun separately using its previous single-human setup: 40 bounded runs passed and two retained their exact unsupported-owner rejections. Frame counts and outcomes match build 91.

Focused reports under `validation/` cover names and research, cancellation, trigger flow, audio and sanitizers, archive extraction, terrain graph equivalence, sprite padding, capacity notices, menu rendering, imports, campaign reveal timing, and punctuation. Combined integration/replay tests, feature labs, presentation/save tests, and Java setup/network checks retain their own reports. Counts and source/executable hashes are recorded in those reports rather than combined into a misleading total.

Both ARM64 and x86-64 native engines are rebuilt. Offline Android packaging compiles all Java sources and DEX, checks manifest metadata, signs with the existing certificate, and verifies 16 KB ELF and ZIP alignment. No physical Android touch/audio/radio session or Android Gradle lint run was performed. Campaign reveal checks use original BIN metadata with explicitly synthetic movie frames; original campaign mission archives were unavailable.

## Remaining limits

The Lurker Defense audio error is fixed, but its authored population exceeds the engine's classic 1,700-unit capacity. Its chooser units cannot spawn in the tested setup. Map details now show an advisory for authored populations above that limit; closed player slots can reduce the actual population, so this is not a blanket import rejection. See [capacity findings](UMS_CAPACITY92.md). Later waves and a full playthrough are not claimed working.

SpecialForces Kerri World and MP2 expose remaining stock-AI gaps. EUD memory operations, extended-player memory tricks, and complete original-engine equivalence remain unsupported or unverified. None of these limitations are silently counted as successful playability.

Use build 92 on every multiplayer participant. Simulation/replay compatibility is **91**, room compatibility is **67**, and save schema remains **5**. Old saves run with the corrected rules; identical behavior to older builds is not promised. Incompatible replay versions are rejected.
