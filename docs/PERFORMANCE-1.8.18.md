# Remastered space-map investigation

No renderer optimization is shipped in 1.8.18. This investigation confirms
avoidable submission work and tests one private prototype. It does not measure
phone FPS or reproduce the unavailable original HD texture pack.

## Why zooming out is expensive

The renderer keeps two HD samples per world-pixel axis. At half zoom it renders
roughly four times as many pixels, tiles and repeated stars. In the synthetic
1040x480 viewport, the HD target grows from 1,568,320 visible samples at 100%
to 6,264,960 at 50%; framebuffer-related storage grows from 16,859,440 to 67,348,320
bytes. Warm stars/empty-space submissions grow from 1,291 to 5,149 draws/frame.

Fully transparent HD terrain still enters the renderer, flushes pending Classic
underlays and submits a quad that contributes no pixels. Stars separately submit
small crops; translucent stars require background copies to preserve exact
byte-rounded blending. Neither operation disappears when the asset cache grows.

The warm test uses about 300 KiB of GPU asset memory. Increasing the configured
GPU cache from 96 MiB to 256 MiB changes none of its draws, uploads, copied regions
or retained asset bytes. Increasing the cache is not a fix for this workload.

## Private prototype

The candidate skips decoded terrain whose alpha is zero everywhere, compacts
sparse dirty patches into bounded row rectangles, and omits Classic underlays
replaced by verified opaque tiles. It preserves foreground writes and existing
blending order. Compaction permits at most 32 rectangles and requires at least 25%
less copied/uploaded area; dense patches keep the original single rectangle.

At 75% zoom:

| Synthetic scene | Draws/frame, baseline → prototype | Copies/frame | Uploaded bytes/frame |
| --- | ---: | ---: | ---: |
| Stars over empty space | 2,289 → 882 | 1,585 → 882 | 2,789,656 → 2,789,656 |
| Mixed platform/space | 2,113 → 1,241 | 1,409 → 1,065 | 2,441,134 → 2,445,486 |
| Opaque terrain | 705 → 705 | 1 → 1 | 1,395,340 → 1,395,340 |

That is 61% fewer draws in the empty-space case, not a 61% FPS improvement.
Mixed-scene uploads rise only 0.18%, versus the larger upload regression in the
earlier unbounded dirty-rectangle experiment.

All 86 baseline/prototype GPU captures match byte-for-byte. The retained and new
cases cover alpha blending, draw order, materials, lighting, fog, Classic/HD,
clipping, three zoom levels, partial terrain, empty creep, missing-art fallback,
and real EGL context recreation. Unlit CPU/GPU comparisons are exact; lighting
keeps the existing small shader tolerance. Water/heat texture masks are absent
from the platform fixture; their source-alpha preservation is source-reviewed.

## Evidence limits and next step

The original Braxis campaign and exact modern star placement metadata are
available. The latter contains 2,832 crops across five layers, compared with 425
in the Classic field. Original HD terrain/star texture pixels are unavailable.
The full-world probe therefore combines the real mission, units and fog with
private surrogate HD terrain shapes and synthetic translucent star texels at the
real modern positions/crop sizes. It cannot establish original HD fragment cost.

The full Braxis world-frame run uses a 640x360 reference viewport before zoom
and gives a more cautious result:

| Real mission layout with surrogate HD pixels | Draws/frame, baseline → prototype | Copies/frame | Uploaded bytes/frame |
| --- | ---: | ---: | ---: |
| Original fogged start, 50% zoom | 2,854 → 2,074 | 2,135 → 1,819 | 3,264,032 → 3,261,302 |
| Revealed platform-heavy view, 100% zoom | 658 → 713 | 478 → 553 | 483,362 → 478,982 |
| Revealed platform-heavy view, 75% zoom | 1,174 → 1,191 | 850 → 911 | 885,148 → 881,644 |

At the zoomed-out starting view, 464 of 720 terrain calls request the same
wholly transparent tile. Its pixels are already cached. GPU asset use stays
below 10 MB across these HD views, within the 96 MiB base budget. Enhanced
effects are disabled: material lighting is not needed to reproduce this work.
The `starSubmissions` diagnostic counts crop requests in the logical viewport,
including requests subsequently clipped by the HUD; `draws` counts actual quads.

All 12 CPU candidate frames match their CPU baseline, and all 12 GPU frames
match their GPU baseline exactly. Eleven cases also match across CPU/GPU.
The remaining baseline fogged HD case at 50% has eight differing HD pixels
across two logical cells: 24 byte channels, maximum channel delta 36. This
pre-existing surrogate-scene difference is unchanged by the prototype and is
recorded separately; it is not claimed as backend parity.

Host CPU and Mesa software-GLES timings are included for diagnosis. Shared host
load and adapter allocations limit timing comparisons; these are not admitted
phone performance measurements. Operation counts and exact rasters support the
recommendation independently of those timings.

The prototype is not ready for blanket shipping: compaction increases calls in
the platform-heavy views. A next candidate needs a stricter cost gate or a
narrow empty-space-only path, followed by original-HD-pack and device checks.
Remaining star
submissions need ordered atlas batching or conservative full-footprint culling
behind opaque terrain/black fog. Simple alpha blending, center-point culling or
a larger cache would not preserve the required behavior by themselves.

Reports: `validation/space160.json` and `validation/space-mission160.json`.
The synthetic receipt binds production renderer inputs; the full-world receipt
binds a private engine snapshot to isolate concurrent unrelated changes.
Generated art and original assets remain outside distributable files.

```sh
python3 tests/run_space160.py
python3 tests/run_space_mission160.py --data /path/to/private/core-data
```
