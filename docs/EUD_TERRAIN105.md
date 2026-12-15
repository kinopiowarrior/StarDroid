# Terrain path checklist correction — test105

The prior broad checklist described automatic path rebuilding after terrain writes as unfinished support. That description was inaccurate. The game keeps terrain artwork, live tile/VF4 flags, cached megatiles and path regions in separate stores. Raw writes to one store do not call the original path builder.

Test105 preserves that separation. Automatically rebuilding all path regions after an EUD terrain write would change map behavior and invalidate stable region identities. It is not added as a compatibility feature.

The existing live terrain adapters already update native height, local placement/walkability queries and rendering when the corresponding authored store changes. Cached path regions and existing long-path/contour data remain separate. Retained tests cover native movement, those live effects, graph preservation, save rewind and exact replay.

A map that explicitly edits the separate classic path-region allocation or invokes a rebuild routine would need a bounded adapter for that exact behavior. No current accepted test-map blocker demonstrates such a call. Arbitrary machine-code execution remains outside the agreed target. This checklist item is resolved as a semantics correction, not claimed as a newly implemented path builder.

See `docs/EUD_TERRAIN99.md`, the 22 SHA-pinned retail instruction witnesses in `tests/inspect_terrain_reference99.py`, and the freshly built test105 terrain report.
