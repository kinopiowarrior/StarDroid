# Remastered space-map zoom diagnosis — 1.8.15

This is a diagnosis, not a performance patch. The requested mission is **The Battle of Braxis**, Brood War Protoss mission 5 (`expprotoss05`, code 305 in `CampaignCatalog.java`). The source was examined and the production terrain/GLES renderer was exercised with synthetic assets. The retail mission, its Remastered platform art, the affected phone and its saved game are not available here. Consequently the exact contribution of each cost on that phone is not established.

## Findings

1. **Zoom-out increases internal rendering area.** `NativeSurface.resizeWorld()` divides both logical dimensions by zoom. The GPU renderer still uses two HD samples per logical axis (`gpu_renderer.cpp`, `begin`: `allocate(..., hd ? 2 : 1)`). Moving from 100% to 75% zoom therefore increases target pixels by approximately 1.78×; 50% gives 4×. The fixed phone screen does not cap the offscreen HD target. Clears, coverage surfaces, fog and terrain all incur the larger area. Java's `Hd2FrameSize` decision applies to the CPU bitmap, not the GPU target.

2. **Space terrain can require extra composition passes per tile.** `Terrain::get()` records whether every decoded texel is opaque. In `gpu_renderer.cpp`, `draw()` can skip the pending Classic underlay only for an opaque tile. A transparent tile instead flushes its Classic underlay: two indexed-mask uploads, a GPU coverage copy and a patch draw, followed by the HD tile draw. Even an entirely transparent synthetic space tile follows this path. Warm caches do not remove these passes. The real mission's proportion of transparent tiles must still be measured with the player's HD pack.

3. **Each visible star is a separate submission.** `TerrainStars::draw()` repeats five parallax layers across the viewport and calls `DetailPlane::draw()` once per visible crop. A crop with partial alpha requires a background texture copy before its draw. Stars are submitted before terrain and fog, including stars subsequently hidden by opaque platform or unexplored terrain. This path remains enabled when enhanced effects are off. The real HD star density and alpha values are unavailable, so synthetic star counts are not claimed as mission counts.

The strongest space-specific candidate is the combined transparent-tile patch traffic and individual star copies/draws, magnified by the larger internal target at lower zoom. These are repeated composition costs, not evidence of slow file loading or insufficient cache. Ordinary GPU rendering in the probe performs no GPU-to-CPU pixel readback; the texture copies above remain on the GPU.

## Measured work

The deterministic viewport starts at 1040×480 logical pixels. The same HUD fraction is excluded at each zoom. These are **synthetic scene counts**, not counts from the retail mission.

| Scene | Zoom | HD target pixels | Draws/frame | GPU copies/frame | Uploads/frame |
|---|---:|---:|---:|---:|---:|
| Opaque ground | 100% | 1,568,320 | 397 | 1 | 3 |
| Transparent space, no stars | 100% | 1,568,320 | 792 | 396 | 793 |
| Stars and transparent space | 100% | 1,568,320 | 1,285 | 889 | 795 |
| Stars and transparent space | 75% | 2,788,632 | 2,289 | 1,585 | 1,411 |
| Stars and transparent space | 50% | 6,264,960 | 5,101 | 3,541 | 3,123 |

The no-star comparison isolates the transparent-terrain penalty at the same resolution. The star comparison isolates the additional submissions/copies. At 50% zoom, world render-target allocations alone rise from 16,859,440 to 67,348,320 bytes; this is separate from the asset cache.

Changing the GPU cache from 96 MiB to 256 MiB gives exactly the same warmed 50% stars/space workload: 5,101 draws, 3,541 GPU copies, 3,122 uploads, and 6,264,960 uploaded bytes (measured after `begin()`, so the frame's palette upload is excluded). Resident GPU assets are only 229,376 bytes. There is no asset eviction pressure in this probe.

The sealed run passes **96,725 checks**, including all five exact CPU/GPU frame comparisons. Full results and source/input hashes are in `validation/zoom-diagnosis157.json`.

Measured host medians for the stars/space scene were 956.676 ms at 100%, 806.600 ms at 75%, and 2557.920 ms at 50%, using Mesa llvmpipe (LLVM 19.1.7). The non-monotonic first two timings show that this run is unsuitable for a relative speedup or device-FPS claim. They include fixture frame setup, CPU submission, software rendering and completion, with no isolation from other host work. The deterministic operation counts above establish the extra work independently of that timing noise.

## Reproduction

Run from the project root, using GLES headers such as those already staged by the lighting tests:

```sh
python3 tests/run_zoom_diagnosis157.py --include build-native/lighting151/include
```

The fixture generates two 64×64 DDS terrain tiles (opaque/transparent), five small star textures and five deterministic parallax layers. It invokes production `Terrain::draw()`, `TerrainStars::draw()` and the GLES renderer, reproducing Classic-underlay-before-HD-tile order. No unit, simulation, lighting, water, fog or Android presentation cost is included. Five small scenes compare CPU and GPU output exactly. Measurements follow two warmups and contain five frames at each setting.

GPU copy counting is added only to a private copy under `build-native/zoom-diagnosis157/instrumented`; production files are unchanged. The report binds source files, generated inputs, binary, log and a synthetic capture with SHA-256. The capture is test artwork, not an in-game screenshot.

## Interpretation and limits

Host software-renderer completion times are diagnostic observations, **not phone frame rate estimates**. Timing includes host driver behavior and can be affected by other processes; operation counts are the more portable evidence. These measurements do not distinguish CPU submission limits from GPU execution limits on the phone. The fixture deliberately isolates composition and does not reproduce the mission's units, AI, effects, fog or exact terrain distribution.

Increasing cache is not justified by these findings. The existing GPU budgets are 96 MiB and 256 MiB; the terrain budgets are 24 MiB and 48 MiB. The fixture checks both GPU tiers with an already warm working set. More cache cannot avoid the same per-frame target clears, draw submissions, indexed uploads or background copies. Real asset churn remains a separate possibility that requires actual pack/device telemetry.

Before choosing a future fix, capture the real save at two zoom levels on the affected device, record CPU/GPU frame times, visible tile/alpha distribution, star draws, patch passes and cache hit/eviction counts, and compare effects on/off. Candidate fixes should preserve star ordering, partial transparency, fog and terrain fallback exactly. No change to those semantics or cache limits is included in this release's lag investigation.
