# test113 implementation notes

This release fixes contextual SCV construction/repair, repeated Lurker unburrow, high-scale text layout, HUD input shielding and zoom locking. It adds map management and immutable custom/multiplayer Match Options, and makes EUD Korean decoding automatic.

## Compatibility

Android/replay/Nearby version 113; Room protocol 82; save schema 22. A mask records expanded larvae selection, single-larva morphing, initial harvesting and smart casting. Its bits are 1, 2, 4, 8 respectively. Classic mask 0 is the default and the interpretation of older snapshots. Runtime, saved-match metadata, replay reconstruction and multiplayer hashes share the same choices. Campaign construction does not inherit custom-match preferences.

UI occlusion is local presentation state. It filters locally selected unit IDs before normal synchronized selection commands are emitted; peers do not need identical HUD scales. Control-group recall remains usable for off-screen units.

## Prerequisite presentation

The existing command wire keeps its shape. Its requirement field now describes the full direct technology list even when fulfilled. Battlecruisers list Control Tower and Physics Lab; Science Facility is implied by the lab. Zerg morphs list research and consumed units where applicable. The command's selected producer is implicit. Visibility and production admission still use the simulation's original or map-authored rules.

Reference: BWAPI documents immediate requirements and Lurker Aspect separately at https://bwapi.github.io/class_b_w_a_p_i_1_1_unit_type.html . The implementation was checked against this project's actual `unit_can_build` rules, including attached producer addons and active technology addons. Arbitrary EUD Boolean requirement programs are not flattened into misleading stock lists.

## Map management

Cached map metadata is disposable; map bytes and successor aliases remain unchanged. Legacy imports are indexed in the background. Filters distinguish uncertain/protected content rather than treating an absent signature as proof of non-EUD. Deletion acts on app-owned imported copies only, is based on a captured selection, rejects changed files and cannot be executed twice. Removing imported bundled examples records tombstones so they do not silently reappear; explicit import restores them.

## Validation and reproduction

Use `tests/release_plan113.json` for the exact current gates, `BUILD113.txt` for build commands, and the independent artifact audit for APK/source/signature/reconstruction checks. Earlier tests and reports remain historical, byte-identical evidence. The unchanged community map ZIP is not represented as newly playthrough-tested.
