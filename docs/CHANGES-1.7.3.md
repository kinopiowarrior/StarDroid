# StarDroid 1.7.3

Remastered Start buttons now line up through idle and hover animations. Zerg steam remains visible around the hovered button. The green main-menu labels use a smaller even size, **14 instead of 16**, and Start labels are centered on their artwork. Terran and Zerg command buttons align with their console frames.

Match Options presents changed controls before preparing the updated lobby. Several changes are combined into one current preparation, avoiding repeated work. Leaving the options page or changing room state does not leave outdated preparation queued.

In both Classic and Remastered, **Selected Hatchery** and **All Hatcheries** are mutually exclusive radio choices. Large group icons use one row and shrink to fit the available panel width, including a full 12-unit selection on a narrow screen. Compact icons keep their existing layout.

App Options shows the Remastered installation check and sprite-type count under **Installed content**. Import progress, cancellation and errors remain visible; successful imports no longer leave a duplicate confirmation below the language settings.

Install over the previous release. Saves, settings and imported graphics remain compatible; no re-import is needed. Android version code is **135**, for ARM64 and x86-64. Engine/replay 123, Nearby 123, Room 86 and save schema 22 remain unchanged.

## Validation scope

[VALIDATION.md](archive/VALIDATION.md) and `NATIVE-BUILD.json` list current source-bound checks. They cover actual menu animation frames, visible steam, label placement, race-specific command slots, one-row groups and their hit targets, settings presentation, room synchronization, movie/cache lifetime and import notices.

The changed Java paths are tested through documented host adapters and actual player-supplied artwork. Unchanged native behavior retains its exact source-bound evidence; the Android libraries are rebuilt for this release. No physical-phone speed, frame rate or driver result is claimed. Game artwork and private signing material are excluded from the deliverables.
