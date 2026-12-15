# Remastered lighting in 1.6.1

The optional **Enhanced lighting & effects** setting uses the user's imported material layers and animated light definitions. Turning it off keeps HD artwork and its original baked colors. Both switches are presentation changes; neither reloads the battle nor changes orders, fog, saves, replay state or networking.

## Asset inputs

| Input | Use |
| --- | --- |
| `main_NNN.anim: bright` | Unshaded color and its own alpha silhouette |
| `normal` | Surface direction: red is X, alpha is Y; horizontal flips reverse X |
| `specular` | Colored specular strength |
| `ao_depth` | Green is ambient occlusion; alpha is surface depth |
| `emissive` | Light produced by the surface itself, added after shading |
| `teamcolor` | The existing player-color mask, applied to bright color |
| `anim/main.lit` | Per-image, per-frame light position, color, intensity and radius |

The checked installation contains 217 bright-layer animations, 216 normal layers and 196 images with 4,193 active light frames. The missing-normal/specular cases use flat normals/black specular. Diffuse-only effects keep their authored color. Partial legacy packs work without `main.lit`.

Bright alpha matters: the real assets have 5,138,745 differing alpha samples across 72,495,178 material pixels, including 112,635 nonzero bright samples where diffuse is transparent. The renderer selects the matching silhouette when lighting changes.

## Rendering

Material shading reconstructs and normalizes the encoded normal, applies the directional light, specular reflection and ambient occlusion, then adds emissive color. Point lights also use per-pixel depth and distance falloff. Terrain already contains baked illumination, so it receives only additional point-light color. Selection, sprite ordering, shadows, cloak handling and the final fog pass remain in their existing draw paths.

Visible sprite preparation happens before terrain drawing. Light collection reuses its hidden/frozen/cloak decisions and additionally requires current tile visibility. Unseen units, remembered buildings, hidden images, closed traps, raw EUD images and undetected cloaked units cannot illuminate the scene using live hidden state. Imported custom images remain excluded by the original geometry/GRP checks.

Lighting draws never advance animation or modify the simulation. Normal lookup, decoded material crops and palette conversions are reused. An unchanged palette skips its expensive rebuild when switching graphics.

## Bounds and measured limits

- Sprite and material crops share the existing **128 MiB** LRU budget; material samples add 14 bytes only to animations with a bright layer. A decoded frame's temporary working set is capped at **64 MiB**.
- Lighting retains at most **512** visible emitters and **8** selected emitters in each 64-pixel spatial cell. Its normal lookup, light curves and cell storage are bounded together to **1,738,752 bytes** (about 1.66 MiB), independent of a full-color framebuffer.
- Flat terrain uses an interpolated radial lookup instead of two square roots per light per output pixel. Objects keep their normal/depth shading.
- Enhanced effects remain optional because a crowded software-rendered scene costs more than baked HD. Host timings in the validation report are comparative evidence, not Android-device FPS claims.

## Research and remaining differences

The public author documentation for [Animosity](https://github.com/neivv/animosity/blob/master/Readme.md) explains the material channels and `.lit` crop coordinates. Its [light-table reader](https://github.com/neivv/animosity/blob/master/src/anim_lit.rs) supplied an independent format reference. These were checked against the actual installation's data and its local rendering definitions. No proprietary shader source or artwork is included in the project.

The bounded forward renderer uses 8-bit compositing and its own shadow order. Terrain falloff uses a sampled curve, and each spatial cell keeps up to eight lights. Build 203 matches the SC4J-SCR host's authored light conversion: radius is in world pixels and intensity is a percentage. It also rejects lights whose circles miss the visible cell and ranks overlapping lights by their peak contribution within that cell. The desktop renderer can accumulate additional lights and uses deferred postprocessing.

Run `python3 tests/run_lighting203.py --help` for the workbook-pinned shader comparison, real imported sprite overlaps and GLES tests. The reference shader is extracted from the caller's checkout at test time.

Run `python3 tests/run_remastered_lighting127.py --help` for the checked material, light, visibility, toggle and renderer tests. Captures require caller-owned data and must remain outside the source archive.
