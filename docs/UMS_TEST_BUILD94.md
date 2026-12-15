# StarDroid UMS test build 94

Build 94 fixes the supplied Lurker Defense terrain, passive extended-owner map admission, unit portrait camera centering, minimap zoom rendering/input, and lobby team naming. Install over the previous app with the same signing identity. All multiplayer peers must use build 94. Start a new Lurker match to receive the terrain fix; old saves contain the broken paths and are rejected with an explicit restart message.

## Lurker terrain

The original 540 out-of-range entries are five real newer Twilight ramp pieces. A full-map comparison found another 666 placements of a sixth piece whose old CV5 group exists but is empty. All **1,206 placements** now use verified collision, elevation, ramp and buildability flags. The original 540 path tiles become walkable; the additional 666 retain their verified unwalkable state while receiving the correct elevation and appearance. The ordinary classic empty tile keeps its old behavior unless the map also contains a verified newer ramp marker. The test compares all 65,536 authored map tiles against the official current CV5/VF4 metadata.

Original map bytes and game archives are unchanged. The renderer assembles approximate ramp artwork from the player's existing classic minitiles. Original newer tileset data takes precedence when supplied; no downloaded game artwork is bundled. This is bounded support for these six pieces, not a blanket walkability fallback for unknown tiles.

The unchanged Lurker map ran for 30,000 frames and recorded 81 combat kills. Runners cross the previously blocked first entrance. The final report verifies new saves and replay progression. This is not a completed winning playthrough. Details: [terrain guide](UMS_TERRAIN94.md), [reference provenance](../validation/terrain94-reference.json), [runtime report](../validation/terrain94.json).

## Nonstandard owners

Safe passive records are admitted with neutral simulation/render ownership and separate raw map identity. That identity is excluded from ordinary player unit/death/loss trigger accounting until a real ownership transfer. Normal ownership behavior remains unchanged. Invalid start-location owner bytes are ignored, and non-playable UMS SIDE padding is normalized before recording a replay.

The two decorative-owner maps now run and verify saves/replays. Their map popup explains the neutral color approximation. The third owner-rejected map explicitly uses EUD memory triggers and remains unsupported. Active, dying or hallucinated extended-owner exploit records are still rejected. Schema 7 preserves passive ownership identity and reads ordinary older schemas, including an independent unchanged-build93 schema6 fixture.

See [ownership guide](UMS_OWNERS94.md) and [focused report](../validation/owners94.json).

## Controls and lobby

- Press the selected unit portrait to center the camera on that unit. Touch, mouse and controller cursor share the behavior; selection and orders are preserved. Visible enemy and neutral units work too.
- The minimap renders at 128×128 independently of battlefield zoom. Terrain, fog, units, alert pings, map aspect ratio and the camera rectangle stay consistent. Camera/order input maps directly to world coordinates at every zoom. The old hidden world minimap is disabled.
- Default force labels read Team 1–4, while authored UMS names are preserved. Wider team columns and slightly narrower player/race cells avoid overlap. Long labels wrap or ellipsize; the thumbnail popup includes the full authored names. Team labels do not override authored alliance/vision/victory flags.
- Non-UMS Team 1–8 controls and rounded color swatches remain available. The thumbnail remains the only map-information entry point, with the existing translucent popup.

Details: [portrait](PORTRAIT94.md), [minimap](MINIMAP94.md), [lobby teams](LOBBY_TEAMS94.md).

## Validation

The final build reconstructs 430 prepared engine files and both generated native sources byte-for-byte from pinned inputs and the ordered patch stack. Both ARM64 and x86-64 Android libraries compile, the complete Java app compiles, and the signed APK passes certificate and 16 KB alignment checks.

Focused native/host UI checks cover terrain, ownership, portrait input, minimap rendering/input, long names/warnings and multiplayer version rejection. Retained regressions cover custom unit names, research, Drone selection on cancellation, UMS triggers/lights/stacking/carriers/text/audio and save/replay behavior. Independent original-source 92 fixtures still load and reproduce classic replay simulation. Historical build 93 validation files remain byte-for-byte unchanged.

The same 40 community archives were rerun: **35 runnable**, **5 explicit EUD rejections**, and **0 unclassified engine gaps**. No new downloads are counted. The cumulative sample remains 95 distinct community downloads plus the separately supplied Lurker map. Downloaded maps and original game archives remain outside the source/APK; existing bundled test maps and licenses are unchanged.

See [corpus report](../validation/ums-corpus94.json) and [final release receipt](../validation/ums-release94.json). These are host simulation, socket and original-art layout checks; physical Android and two-phone testing remain outstanding.
