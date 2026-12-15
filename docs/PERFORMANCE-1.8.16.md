# Space rendering: next steps

No performance change is shipped by this investigation. The previous measured
hotspots are still the small per-tile/per-star submissions and copies, multiplied
by the larger offscreen target when zooming out. More asset cache does not remove
that work. Retail campaign data is now available, but the affected phone and HD
art pack remain unavailable. These prototypes still use synthetic assets; they
were not rerun with the retail mission.

## First: stop drawing fully transparent terrain

`Terrain::get()` currently classifies tiles as opaque or non-opaque. A tile with
zero alpha everywhere still reaches `gpu_renderer::draw()`: it flushes the pending
Classic underlay, copies coverage, then submits a quad whose shader discards every
pixel. Cache a third classification for wholly empty tiles and skip that no-op
submission. Keep pending Classic writes until a valid existing barrier.

Two **private, unshipped** prototypes were compared with the current renderer.
Both restrict the skip to non-creep tiles with enhanced effects off. The second
also flushes pending writes at terrain-row boundaries to limit large dirty
rectangles. No production source was edited.

At 75% zoom in the synthetic stars/empty-space scene:

| Variant | Draws/frame | GPU copies/frame | Upload calls/frame | Uploaded bytes/frame |
| --- | ---: | ---: | ---: | ---: |
| Current renderer | 2,289 | 1,585 | 1,411 | 2,789,656 |
| Skip empty tiles | 882 | 882 | 5 | 2,789,656 |
| Skip plus row boundaries | 897 | 897 | 35 | 2,789,656 |

This is about **61% fewer draw calls**, not a 61% frame-rate improvement. Five
synthetic scenes per prototype are pixel-identical to the baseline; all three
variants independently match the CPU compositor and real Mesa GLES output.

There is an important limit: in the mixed platform/space scene, the simple skip
reduces draws from 2,113 to 1,233 but increases uploaded bytes from 2,441,176 to
4,630,436. Delayed writes merge into overly wide dirty rectangles. Row boundaries
reduce that to 2,781,464 bytes, still about 14% above the baseline. Therefore a
shipping implementation should combine empty-tile skipping with bounded dirty
regions/spans, and omit pending underlays actually covered by a verified opaque
tile. Blindly merging all pending writes is not enough.

Before shipping, verify nonzero-alpha tiles, missing-art fallback, creep edges,
animated terrain/effects, lighting, clipping, HUD boundaries, fog, mode changes
and context loss. The probe deliberately does not claim that full regression
coverage or a measured phone speedup.

## Then: reduce star submissions

The five star layers already have source atlases, but each crop gets a separate
pose/texture identity and draw submission. Reuse layer atlases and batch ordered
quads or instances. For crops that need the previous background, only share a
snapshot among proven non-overlapping draws, preserving the existing order at
overlaps. Avoid replacing tiny crop copies with unnecessarily huge full-screen
copies; fewer calls can otherwise increase memory traffic.

Ordinary hardware alpha blending is not automatically an exact replacement:
the current shader rounds byte values explicitly after each blend. Preserve that
result, or establish and disclose an acceptable visual difference through tests.

Conservative culling can also omit an HD star when its entire covered region is
hidden by opaque terrain or by the current HD renderer's fully black fog. Partial
occlusion must preserve the visible portion. This needs actual terrain/visibility
inputs; simply dropping stars by the tile containing their center would be wrong.
Star batching and culling were reviewed in source, not implemented or benchmarked
by these prototypes.

## Later: cap offscreen resolution

The current GPU target keeps two HD samples per world-pixel axis while zoom
increases visible world dimensions. A display-resolution cap could prevent the
1/zoom² growth, but it is a quality tradeoff and a wider renderer change. The GPU
sprite path currently rejects density other than two and several coordinate,
lighting, coverage and fog calculations assume that density. Changing only the
allocation scale would trigger fallback rather than provide a correct fix.

Start with the avoidable submissions above. Consider a resolution option only
after measuring the remaining phone bottleneck and checking zoomed-out detail.

## Reproduce the private prototypes

```sh
python3 tests/run_space_plan158.py --include build-native/lighting151/include
```

The script copies renderer inputs under `build-native/space-plan158`, changes
only those private copies, generates synthetic textures, and compares baseline
and prototype captures. Source/binary/capture bindings and operation counts are
recorded in `validation/space-plan158.json`. The source is checked unchanged
afterward. Each count follows one warmup; host timings are not used for speedup
or phone-FPS claims. No original game files are included.
