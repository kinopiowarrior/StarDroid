# Water rendering fix — build 164

## Cause

Enhanced effects called `TerrainWater::apply` for each visible liquid tile on every display frame. For water this evaluates 4,096 CPU pixels per tile: four bilinear animated normal samples, normalization, displaced mask and diffuse samples, and a camera-dependent highlight. The resulting scratch tile has no stable GPU identity, so the GLES renderer packs and uploads two textures for every tile again. Zooming out increases visible tile count and multiplies both costs. The build163 light-field experiment reduces later light shading, but cannot remove this earlier CPU water pass.

This was not a cache-size problem. A larger cache cannot reuse an identity-zero, camera-dependent scratch image.

## Change

On the GLES renderer, normal water now evaluates that same distortion, mask and reflection formula in the terrain fragment shader. It retains the two animated normal fields, their half-frame blend, world-anchored motion, camera-dependent highlight, displaced mask intersection, source alpha and byte truncation. No water resolution, animation rate or lighting setting is reduced.

The diffuse tile, masks and authored normal frames have stable immutable identities. They share the existing bounded GPU LRU; there is no larger or separate unlimited cache. Normal-frame identities survive animation wrap, and loading a different asset set creates new identities. Consecutive ticks retain the previous look-ahead normal frame instead of decoding it twice. A cropped draw still uploads the complete tile so refraction can sample across its visible crop edge.

Ordinary graphics, Classic rendering and heat/lava continue through their existing paths. The original CPU water formula remains the fallback if the scene sink does not support water rendering or water shader setup fails. The old performance test and build163 lighting test remain independent. The new water path is automatic with GLES and enhanced effects.

## Validation

`tests/run_water164.py` compares the actual terrain draw path against the delivered build163 source and an independent CPU DetailPlane reference, using valid synthetic DDS containers and masks through the production loaders. It runs a real headless EGL/GLES context (Mesa software rendering), not a mocked shader.

Coverage includes:

- Full, partial and zero water masks, partial alpha and cropped tile edges.
- Moving and negative camera positions, late frames, animation wrap and rewind, and unequal normal texture dimensions.
- Both rendering densities, the existing performance test, lighting enabled/disabled, and build163 light-field test combinations.
- Paused-frame texture reuse, normal-frame reuse, bounded cache pressure and a large preceding transient sprite.
- Context recreation, asset reload and unsupported-water-shader fallback.
- Unchanged nonwater graphics and heat/lava.

Final evidence is recorded in `validation/water164.json`, with source hashes and the exact delivered163 baseline hash (`50de393670c90bee4a2299faf0469f84958d4ac11814e2a272988b544d3efc6c`). The completed run used the pinned NDK headers and real Mesa GLES. Each baseline/candidate/fallback run passed 60 CPU/GPU cases, with 138 captures compared. Unchanged paths and forced shader-unavailable fallback match delivered163 exactly. New water output differs by at most one RGB byte step without dynamic lights and two with lights in these fixtures. The test gate allows at most three; no alpha or resolution change was introduced.

## Measured water workload

At a 512×384 logical battlefield with 192 visible water tiles, each frame previously evaluated 786,432 water pixels on the CPU. The new GPU path evaluates zero water pixels on the CPU. Warm-frame texture uploads fall from 387 to 3, and upload bytes from 6,685,696 to 394,240. Paused water performs zero mask/normal uploads; animation uploads only shared normal frames when absent from the cache. The shared cache remains within its existing 96 MiB test budget, including maximum accepted 512×512 normal fields and prior sprite pressure.

Median milliseconds for the same synthetic zoomed-out workload (five measured frames after warm-up, `glFinish` included, readback excluded):

| Existing options | Delivered163 | Build164 |
| --- | ---: | ---: |
| Both tests off; full density | 272.94 ms | 37.33 ms |
| Old adaptive test; lower density | 216.97 ms | 13.51 ms |
| Lighting test; full density | 231.72 ms | 37.72 ms |
| Both tests on | 202.14 ms | 12.01 ms |

These are host software-GLES timings, not phone frame rates. Their main supporting evidence is the directly counted elimination of CPU pixel work and repeated tile uploads. The water fix itself does not lower rendering density; lower density in the table comes only from the pre-existing adaptive test.

## Limits

Synthetic scenes exercise the rendering code and its boundaries; they are not captures of the user's exact map or assets. Mesa wall-clock measurements demonstrate this local workload only and are not Android phone FPS. GPU floating-point rounding can differ from the CPU calculation by a small number of byte values; the report records measured pixel differences instead of claiming universal bit-exact output. No campaign, AI, replay simulation or synchronized game-state code is changed.
