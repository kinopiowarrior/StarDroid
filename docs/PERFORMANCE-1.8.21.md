# Enhanced-lighting experiment — StarDroid 1.8.21

Enable GPU rendering and Enhanced lighting & effects, then turn on **Test lighting optimization** in App Options. In-game: Video Options → Test optimizations → Lighting test. Leave the older Test optimizations switch off to isolate this change. Compare the same camera/zoom after assets finish loading, with Show FPS on. The new switch is independent, persistent and off by default.

## Why this path is expensive

The normal GPU material shader samples material textures and evaluates up to eight local lights for every affected fragment. Zooming out increases the world pixels and surfaces being drawn. A larger sprite cache does not remove that repeated shading work. This experiment targets that work; it does not enlarge the sprite cache or change CPU rendering.

## What the test changes

- Builds three directional point-light fields on an eight-HD-pixel grid and interpolates them when drawing terrain and materials.
- Reuses a field when light positions, colors, radii, intensity, cell membership, curves and viewport bounds are unchanged. No extra full-frame hashing is needed.
- Preserves full world/unit/HUD resolution, static sun lighting, normal-map detail and emissive texels. The older resolution-changing test remains separate.
- Limits the optional workspace to the smaller of 16 MiB and one-sixteenth of the GPU cache profile: 6 MiB on the base profile, 16 MiB on the expanded profile. Unsupported shaders/targets or an oversized workspace use the original lighting.
- Releases the optional field when disabled or trimmed. Tests cover resize, same-grid viewport changes, context loss and recreated resources.

## Measured work and timing

The controlled flat scene contains 98,304 world fragments. Original cell lists required 536,576 light visits. The first experimental field used 1,617 samples and at most 12,936 light-loop visits (about 41.5× fewer), plus texture sampling when drawing. Its field occupied 38,808 bytes. Unchanged later frames skip that field pass.

Five-sample host software-GLES median frame times, including the host fixture work:

| Controlled scene | Original | Test |
| --- | ---: | ---: |
| Sparse scene | 6.55 ms | 7.90 ms |
| Dense lights, one layer | 10.31 ms | 7.64 ms |
| Dense lights, three overlapping layers | 29.85 ms | 19.24 ms |

These are Mesa software-renderer timings, not phone measurements. The sparse scene is slower with the test; denser scenes improve in this run. Timing varies between runs. Fewer light calculations alone do not establish an overall FPS gain on a phone. Keep the switch optional until testing on the affected device and mission.

## Visual tradeoff and checks

The local glow is approximated. Blending multiple light directions and using a shared height can change moving highlights/reflections, especially with opposing lights on tall surfaces. It is not pixel-identical to the original lighting.

Twelve material tests vary normals, depth, flip and opposed colored lights. The worst average RGB-channel error was 4.35/255; the largest individual channel difference was 31/255 in the deliberately adversarial maximum-height/opposed-light fixture. Flat terrain differed by at most 1/255. These bounds describe the tested fixtures, not all imported art.

With the test off, all 24 baseline renderer captures match delivered build162 exactly. Forced unsupported-target and workspace-budget fallback match the original lighting exactly. Static lighting without local emitters, opaque foreground pixels, camera/light updates, all material inputs and old adaptive-density interactions are covered by the current source-bound report.

No physical Android measurement or complete retail HD asset pack was available. See validation/lighting163.json and validation/lighting-options163.json for inputs, capture hashes, work counters, timing samples, quality metrics and settings tests.
