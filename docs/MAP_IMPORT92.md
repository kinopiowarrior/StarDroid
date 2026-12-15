# Map imports and popup checks, build 92

Map and ZIP imports stay in the classic map-selection screen. A themed popup reports reading bytes, maps found, validation/install progress, and the final accepted/rejected counts. A selected file that cannot be read does not prevent other selected files from being imported. The final message reports both source failures and rejected maps.

The worker owns completion. It releases the mutation lease and publishes its final immutable state before any Activity callback runs. A recreated Activity reconnects to that state. Late progress cannot overwrite completion, and a queued callback cannot reopen a dismissed result. Returning from the Android picker no longer routes this operation through App Options. Cancelling the picker does not start an import.

The running popup blocks underlying controls and cannot be dismissed while files are being changed. The terminal popup has Close; Back/Escape and Enter use the same guarded close action. A successful import refreshes the collection and selects its first map once. Preview errors refer to that newly selected map, not a stale error from a previous selection.

Both map-information and import popups use a translucent dark panel and a lighter backdrop dim, retaining the original fonts and red borders. The map-information popup keeps its scrollable description and aspect-correct minimap. The bundled-map credits button and dialog are removed; attribution and license files remain in the project.

## Reproduce

```sh
python3 tests/run_map_import92.py --java-home /path/to/jdk
python3 tests/run_map_details92.py --data /path/to/caller-game-archives --java-home /path/to/jdk
# Optional caller-provided capacity-warning fixture:
python3 tests/run_map_details92.py --data /path/to/caller-game-archives --java-home /path/to/jdk --warning-map "/path/to/Lurker Defense SOLO 1.37.scx"
```

The first runner executes the production staging/install code, immutable state, worker, and selected MainActivity methods. Activity view/provider/executor primitives are test doubles. It covers individual maps, ZIPs, empty/non-map files, provider disconnection, partial/all failure, unchanged map bytes, deduplication, path isolation, temporary-file cleanup, lazy provider queries, lease release without an Activity, and Activity recreation.

The second runner executes production drawing and popup callback methods with an AWT Canvas adapter and caller-owned original interface assets. Captures include solo and multiplayer selection, lobby details, long/empty descriptions, wide/tall minimaps, landscape/portrait output, actual bundled Eclectic Defense metadata, reading progress, partial completion, and long errors. Pixel checks verify that changing the image beneath each panel changes its visible pixels; text remains readable. It also tests modal hit isolation, repeated completion polling, stale callback suppression, and a map that completes before the first queued UI update.

The optional caller map fixture renders the uploaded Lurker Defense map unchanged and verifies its actual 2,248 authored-unit / 1,700 simultaneous-unit capacity notice. Solo and multiplayer selection rows truncate safely; Map Information retains the complete notice in its scrollable description. A separate stress capture preserves the same unit records while appending the notice after a 61,125-character description, verifying the final line remains reachable and does not overlap Close. The map and extracted data remain caller inputs, outside the packaged project.

The Canvas adapter applies bitmap Paint alpha, allowing `CampaignReveal92Test` to exercise production `NativeGlue.draw` with actual campaign BIN records. It checks all three choices in both campaign selectors, disk flags 4, idle flags 7, and hover flags 12, before the unchanged 670ms entry gate, at immediate full-opacity reveal, on later frames, during exit, and on hover changes. Campaign characters have no fade-in. Unrelated menus retain their authored BIN fades. Movie frames are deliberately synthetic opaque images because the separate original campaign movies were not available. This verifies opacity and timing, not the artwork or decoded animation itself.

Reserved Western FONT slots no longer turn Unicode bullets, ellipses, dashes, euro signs, or trademark symbols into stray letters or empty blocks. Those symbols use the existing Unicode fallback with the menu palette. ASCII, Latin-1 accents, and Russian font mappings are unchanged. `Punctuation92Test` checks real glyph pixels, color caching, measurement, and wrapping.

The final run passes 8,083 map UI checks (including the optional caller map), 143 import checks, 1,005 campaign reveal checks, and 181 punctuation checks. Frozen build 91 fails the focused campaign-opacity and reserved-font-slot negative controls.

Results and source hashes are in `validation/map-import92.json`, `validation/map-details92.json`, `validation/campaign-reveal92.json`, and `validation/font-punctuation92.json`. These checks do not substitute for physical Android picker, touch, keyboard, graphics, or Activity tests. Process-wide state survives Activity recreation, not termination of the Android process. Real MPQ and scenario admission are covered by the separate native suites.
