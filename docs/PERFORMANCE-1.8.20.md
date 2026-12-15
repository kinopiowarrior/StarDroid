# Optional renderer test mode

The optimization test button is off by default. It changes rendering only:
AI, game speed, networking, saves and replay rules are unaffected. Switching it
off restores the existing rendering path. This is a phone-comparison option,
not a claimed FPS gain on any device.

The GPU experiment combines these changes:

- Skip decoded terrain with zero alpha before animation, upload or a draw
  barrier. Opaque/partial tiles, missing artwork and Classic fallback retain
  their ordering. Water and heat retain source alpha.
- Upload each star layer as one atlas. Group non-overlapping stars into bounded
  batches, with an order barrier before any overlap. The shader preserves
  integer, per-star alpha rounding; it does not substitute hardware blending.
- Skip a star only when its entire visible footprint is covered by fresh,
  verified opaque terrain. Partial, missing and unknown tiles never qualify.
  The mask is rebuilt from the current frame, including the actual base/creep
  selection. No previous-frame visibility mask or center-point test is used.
- Merge nearby star background-copy rectangles only when the extra area is
  bounded by 512 pixels per saved copy, with a 65,536-pixel rectangle limit.
  A sparse field never automatically becomes a full-screen copy for each batch.
- Remove opaque tiles' redundant Classic underlay writes while preserving
  foreground writes. Compact dirty patches only with a strict cost gate: at
  most four rectangles, at least half the area saved, and 32,768 logical pixels
  saved per extra draw. Small platform patches keep one submission.
- Reuse unchanged palette and fog-remapping uploads.
- At 70% zoom or below, render HD battlefield samples at 1x instead of 2x per
  logical world pixel. Return to 2x at 75% zoom or above. The gap prevents
  repeated reallocations at the threshold. HUD and menus retain their normal
  resolution. This is an explicit detail/performance tradeoff; fine texture,
  cloak and fog-quantization detail can differ at the lower sampling density.

Atlas staging is bounded, and unsupported/oversized atlases fall back to the
existing crop path before any batch pixels are submitted. GPU errors retain the
app's existing CPU fallback. The test mode does not increase the cache budget.
A larger cache cannot remove repeated work on already-resident textures.

Validation and workload results are recorded in
`validation/render-optimizations162.json`, `validation/stars162.json`, and the
separate mission probe. They use production GLES shaders on a Mesa software
renderer and synthetic HD artwork. They do not measure physical Android GPU
performance, thermal limits or the reporter's imported Remastered texture pack.

## Measured host workload

At 75% zoom in the synthetic 1040×480 view, with full HD density retained:

| Scene | Draws/frame: shipped161 → test | Copies/frame | Uploaded bytes/frame |
|---|---:|---:|---:|
| Stars over empty space | 2,289 → 7 | 1,585 → 882 | 2,789,656 → 2,873,112 |
| Mixed platform/space | 2,113 → 366 | 1,409 → 801 | 2,441,134 → 2,499,246 |
| Opaque terrain | 705 → 705 | 1 → 1 | 1,395,340 → 1,394,316 |

Batch vertices add a small upload cost while removing many draw calls. These
counts are not FPS percentages. In the 640×360-view adaptive probe at 50% zoom,
the battlefield target uses 9,401,600 bytes instead of the same logical view's
31,097,600-byte 2x target; asset-cache memory is separate.

All 86 common raster captures match the exact delivered161 renderer byte for
byte with the test both off and on at full resolution. Each candidate run
passes 155,724 checks across 94 raster cases, including additional star overlap,
clipping and adaptive-resolution tests. Sample-local adaptive effects match
the corresponding HD sample; material lighting keeps the existing tolerance.
Cloak's neighboring-sample behavior is checked for stable rendering, not falsely
called identical to full density. Analytic tests cover black/partial/full fog,
Classic fallback synchronization, foreground writes, resource trimming, mode
switches and resolution hysteresis. The independent star-mask suite adds
117,367 geometry, ordering, fallback and bounded-staging checks.

The real Braxis mission probe uses original units, terrain placement and fog,
with Classic-derived HD terrain shapes and synthetic 320-star geometry. The
actual modern star metadata and HD texture pixels were unavailable for this
run; its operation counts therefore must not be compared directly to the older
2,832-star-metadata probe.

| Braxis view at 50% zoom | Draws/frame: OFF → full-resolution test | Copies/frame: OFF → full → adaptive |
|---|---:|---:|
| Original fogged start | 2,132 → 338 | 1,413 → 713 → 133 |
| Revealed platform | 1,856 → 726 | 1,136 → 379 → 173 |

This is not a universal reduction in every cost. In the fogged 100% view,
uploaded bytes rise from 764,328 to 909,224 (+19%) and copied pixels from
2,626,384 to 2,890,832 (+10%), despite fewer driver calls. Phone profiling is
needed to determine that tradeoff's net effect. This is one reason the option
remains a reversible test instead of becoming the default.

The mission probe verifies 24 baseline CPU/GPU captures against OFF, 16 exact
same-density ON comparisons, 30 candidate GPU scenes and 66 unchanged
simulation-state checks. The 50% adaptive fogged result differs in six byte
channels (maximum32) from nearest-downsampling the full-density result; the
revealed adaptive view matches that reference. Existing OFF CPU/GPU differences
are recorded separately and remain unchanged. No claim of general CPU/GPU or
retail-HD pixel identity is made.

Presentation is checked separately in `validation/composition162.json`: 40
real GLES cases cover densities1/2, full/cropped worlds, filtering, an external
EGLImage overlay, letterboxing and widescreen. Opaque high-frequency HUD pixels
remain byte-identical across world densities. These host tests do not exercise
Android's physical SurfaceTexture/BufferQueue lifecycle.
