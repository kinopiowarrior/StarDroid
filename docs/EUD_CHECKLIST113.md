# StarDroid test113 checklist

Continues the delivered test112 source. APK and source share build 113, save schema 22 and the new match options. Current validation is listed in `tests/release_plan113.json`; historical evidence remains unchanged.

## Requested fixes and features

- [x] An SCV can resume an unfinished friendly Terran building by tapping it after the previous builder dies, stops or receives another order. Resume does not charge construction cost again.
- [x] Tapping a damaged repairable friendly mechanical target with an SCV issues Repair. Normal ownership, eligibility and resource rules remain.
- [x] Scale and center the select cursor inside its button.
- [x] Fit campaign transmissions and custom-map messages at larger interface/text sizes, keeping the speaker and first/last lines visible.
- [x] Block battlefield selection through HUD panels and controls, including units covered inside a drag-selection rectangle.
- [x] Replace “Allow zoom out” with “Allow zooming.” Disabling it locks both directions at 1× across touch, mouse and controller inputs.
- [x] Show complete direct technology prerequisites, including Control Tower and Physics Lab for Battlecruisers. Include Zerg morph research/source units and Archon pairs. Omit implied addon parents and the producer already selected.
- [x] Make repeated Lurker unburrow commands harmless during and after the transition; retain movement and collision afterward.
- [x] Add Map Options between Maps and Import: All/UMS/EUD/Melee/Unclassified filters; name, date, size, players and dimensions sorting; selected-map deletion and all-imported-map deletion. Single deletion requires one confirmation, all deletion two. Original source files and saved games are retained.
- [x] Add Match Options in custom and multiplayer setup: Hero Mode, expanded larva selection, one-larva SC2-style morphing, starting-worker harvesting and smart casting. Match rules are synchronized and retained by saves/replays. Campaigns use classic behavior. UMS permits these options except Hero Mode; automatic harvesting touches only idle starting workers.
- [x] Make Korean legacy decoding automatic for EUD maps and remove their language selector. English and valid UTF-8 remain supported. Ordinary non-EUD custom maps retain their separate language choice; archive campaigns retain their game-file encoding.

## Match Options defaults

New automatic harvesting and smart casting are off until enabled. Existing larva preferences seed new custom/multiplayer settings once. Starting harvesting issues normal mineral-gather orders to idle human workers near a resource depot. Smart casting chooses one eligible caster for each targeted spell command, including energy reservations for queued casts; ordinary army orders and group transformations keep their normal behavior.

Previous snapshots without Match Options load with the classic zero mask. Options are fixed when a match starts, so saved matches resume with their recorded settings. Other players cannot change a host's choices.

## Validation boundaries and retained EUD scope

Tests use the actual native engine for gameplay, saves, replays and deterministic multiplayer input; host graphics adapters exercise production Java layout and input methods with original game fonts. No physical Android or two-phone radio test is claimed. The previous 32-map community collection is byte-identical; this cycle is not a new full-map playthrough audit.

Map-authored EUD requirement programs continue to govern production. Their arbitrary Boolean conditions are labelled map-defined rather than replaced with an incorrect stock prerequisite list. Protected maps can remain unclassified when EUD detection is inconclusive.

64-bit wireframe layout, timing profile and continue-after-EUD-error settings remain separate EUD options. Only the language policy changes in this cycle.

Keys Movement and Bounce Ball remain skipped. Windows machine code/DLL execution, arbitrary native callbacks/client layouts, unrestricted allocator edits and the previously documented bounded EUD gaps remain outside the agreed target. Original AI still uses native adaptations described in test112; exact retail equivalence and complete UMS playthrough coverage are not asserted.
