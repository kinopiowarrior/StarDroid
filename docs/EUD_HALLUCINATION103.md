# Image drawing modifier16 — test103

Image modifier16 now draws through the caller's original tileset `shift.pcx`
palette. Each opaque GRP pixel indexes this 256-byte remap directly, including
player-color indices8–15; transparency, horizontal flips and clipping retain the
normal raster rules. This implements the actual hallucination/shift rendering
operation instead of swallowing the unsupported modifier or drawing ordinary
unit colors.

Only coloring-data selector0 is admitted. The original handler adds
`256 × coloringData` to the start of a single 256-byte palette; other selectors
enter adjacent process storage rather than additional declared palettes.
Nonzero low/high selector bytes remain a visible unsupported-operation error.

## Evidence

Pinned [Teippi image.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.h)
names `Hallucination = 0x10` and defines the image-render table's12-byte entries.
Its [offsets.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h)
locates that table at `0x005125A0`.

Read-only inspection of the supplied, hash-pinned1.16.1 PE establishes the rest:

- Image16 handlers are `0x004D5210` and `0x004D51A0` (normal/flipped).
- They temporarily copy256 bytes from `0x0052E4C8 + 256 × coloringData` into the
  normal pixel-remap table, invoke the normal/flipped GRP rasterizer, then restore
  the prior table.
- The loader at `0x004D6D37` loads `Tileset\\%s\\shift.pcx` into that256-byte area.
- Both literal and repeated opaque pixels index the remap; no team-color pass
  follows it.

`tests/inspect_eud_hallucination103.py` verifies12 exact instruction/data
witnesses without executing the PE. Its receipt is
`validation/eud-hallucination-reference103.json`. No executable code or asset
palette bytes are copied into production; assets remain caller supplied.

## Tests

`tests/eud_hallucination103_checks.h`, included in the vision103 suite, checks
all256 source colors against the original palettes for all8 tilesets, normal and
flipped rendering, three owners, transparent margins, each screen edge, untouched
output guards, rejected selectors, and unchanged synchronized simulation state.
The suite's final result is `validation/eud-vision103.json`.

Final frozen-source result: **PASS**, 178,779 suite assertions, including the
modifier16 checks, with source and original game-data hashes unchanged. The
retained vision and authored sight12 saves/replays also pass in that same binary.

The final original God Tower4/5 Modern runs pass this rendering boundary and
reach frames557/558. They then fail the harness's ordinary-movement assertion,
so map-authored controls remain unverified; neither map receives a gameplay pass.
