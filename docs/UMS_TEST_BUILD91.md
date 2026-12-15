# Map information and UMS test build 91

StarDroid 1.1.1 UMS test 91 continues build 90. Install the signed APK over the existing app; its signing identity is unchanged. This is a compatibility test build.

## Map selection

The solo custom-game and multiplayer map screens no longer show the scenario description inline. Tap the map thumbnail or Map information to open the same classic-style popup in solo setup, multiplayer setup, or the multiplayer lobby.

The popup uses the imported game fonts and red menu borders. It shows an enlarged, aspect-correct minimap, the map title and metadata, and a separately scrollable description. Long titles wrap within two rows; long descriptions retain up to 65,536 characters and can scroll to the final line. Missing previews and empty descriptions have readable fallbacks. Compatibility notices remain accessible inside the popup.

Touch scrolling, scrollbar dragging, wheel scrolling, keyboard navigation, and gamepad scrolling share the same bounded content area. Close, Back, and Escape dismiss the popup. Opening it dismisses lobby chat input; modal hitboxes prevent clicks reaching the map screen underneath. The underlying map screen's information, start, cancel, and credits controls have separate space.

## Additional UMS fixes

- Leaderboards are shared by all players and reflect the latest leaderboard trigger, including computer-owned triggers. Computer visibility is also global.
- Set Alliance Status updates the owner's Allied Victory mode consistently. Allies and Neutral player groups use the correct outgoing relationship.
- Both Create Unit actions reject requested Players 9–12 while retaining neutral ownership for valid mineral and geyser creation.
- Set Doodad State changes one matching door or trap per action.
- Placed add-ons and Nydus canals require reciprocal serial references within the same UNIT section. Editor link flags and proximity alone no longer create links.
- Initial cloak and burrow respect technology availability, preserving existing hero/Lurker exceptions and innate cloak. Percentage normalization is defensive; previous setters already capped the resulting values.

Details, primary references, and reproduction commands are in [the action audit](UMS_ACTIONS91.md) and [the loader audit](UMS_LOADER91.md).

Build 90's custom unit names, lights/stacking, text refresh, and carrier Attack highlighting remain included. The exact bundled feature labs were rerun successfully after these changes.

## Validation and maps

The new action suite passed 154 checks. Loader tests passed 521 new checks and 41 prior map-data checks. Existing tests passed 1,542 integration checks, 156,246 replay checks, 1,404 bundled feature-lab checks, and 25 presentation/save/viewpoint checks. Java network and setup regressions also passed. Source and executable hashes are recorded in the build-91 JSON reports under `validation/`.

The 42-map community corpus was rerun on the combined build: 40 passed bounded native simulation/render/save checks, and two produced their expected unsupported extended-player rejection. Their frame counts and outcomes matched the build-90 corpus run. This is not a claim of completed human playthroughs. There are 55 distinct downloaded maps across the build-89 and build-90 work; build 91 adds no new downloaded maps. The APK still contains five maps, including the two original CC0 feature labs. See [corpus provenance and instructions](UMS_CORPUS90.md).

The UI audit passed 5,603 render/layout/input-helper checks and nine input-route checks. Original-asset desktop renders check the actual map-screen and popup drawing code at 640×480, widescreen physical output, and multiple logical widths. They cover long and empty descriptions, repeated frames, long titles, wide/tall minimaps, missing previews, scrolling to the bottom, and modal control isolation. The final UI report is `validation/map-details91.json`.

Both ARM64 and x86-64 native engines are rebuilt. Offline Android packaging compiles all Java sources and DEX, checks manifest metadata, signs with the existing certificate, and verifies 16 KB ZIP alignment. Android Gradle lint and physical Android touch/audio/radio testing were not performed. Separate original campaign mission archives were unavailable for the loader audit.

## Compatibility limits

Use build 91 on every multiplayer participant. Simulation/replay compatibility is 90 and room compatibility is 66. Save schema remains 5. Old saves that contain different per-player leaderboards use the saved Player 1 board as the shared fallback until a new leaderboard action runs; the historic last action cannot be reconstructed from those saves. Old replay footers with incompatible simulation versions are rejected.

EUD memory triggers, extended owner memory tricks, full original-engine equivalence, and complete winning playthroughs of all community maps remain unverified or unsupported as described in the audit notes. Existing saves run with the corrected rules; identical behavior to older builds is not promised.
