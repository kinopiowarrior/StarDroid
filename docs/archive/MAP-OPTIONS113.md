# Map collection changes in test113

The map-selection screen now has an **Options** button between **Maps** and **Import maps/ZIP** in solo custom and multiplayer setup.

- Filters: all maps, UMS, EUD, ordinary melee, and unclassified maps.
- Sorting: name, newest/oldest date added, largest/smallest file size, player count, and map dimensions.
- Delete selected map: one confirmation, with the selected import named.
- Delete all app maps: an initial confirmation and a separate final confirmation. This includes imports hidden by the current filter.

Filters and sort order persist. Changing a filter selects a visible map; an empty result clears the preview and blocks launching or deleting a hidden selection. Explicit import resets the filter to All so the imported map is immediately visible. Collection deletion is unavailable in an active multiplayer lobby and while another imported-data operation owns the file-operation lease.

## Classification and storage

`NativeMapCatalog113` uses the existing bounded `NativeMapInfo` CHK parser. Import validation supplies classification without a second archive read. Existing imports are indexed on a background thread when options or a saved filter need them. A small versioned `.catalog113` sidecar caches metadata, including date added; older imports use their stored file timestamp. Sorting and filtering use cached records rather than reopening map archives.

The EUD filter includes positively identified EUD maps. Protected maps can hide EUD signatures; unreadable or uncertain maps remain available under All and Unclassified. Their original bytes remain untouched. Map type is an inspection result, not a full-playthrough compatibility claim.

Deletion accepts only content-hash-named regular files in the app's `melee-maps` directory. It refuses external paths, symlinks, stale confirmation snapshots, and replaying an already consumed deletion. It removes the imported copy, display-name metadata, scenario aliases and catalog record. It never deletes original provider files, saves, game data, or the built-in Weave resource. Deletion markers prevent automatically bundled sample maps from reappearing on the next visit; explicit reimport clears the marker. Existing `.name` / `.names112` scenario-chain aliases remain compatible.

## Validation

`tests/run_map_options113.py` executes production popup rendering and callbacks against an AWT Android-graphics adapter with caller-owned original fonts. It exercises filter selection, hidden-selection guards, single/all cancellation, both all-delete confirmations, busy-operation guards, background indexing and deletion, and multiple menu languages/viewports. It also renders long mixed Korean/English map descriptions and the original Korean Zombie Invasion map, checking word preservation and both scroll endpoints. Menu descriptions use their own fixed menu font, independently of in-game interface/message size. `MapCatalog113Test` exercises metadata restart persistence, import deduplication, source aliases, safe deletion, explicit restoration, protected/unreadable handling, and a collection exceeding 2,000 maps. Retained import92 staging/worker tests run without modifying historical test files or reports.

The source-bound report is `validation/map-options113.json`. Captures stay in the ignored build directory because they use caller-owned game assets. This is host Java/rendering validation, not a physical Android/provider/device test.
