# Classic GPU renderer

When GPU rendering is selected, Classic now draws its battlefield into an
integer palette-index framebuffer on GLES3. This replaces the previous path
that rasterized terrain and unit images into a CPU bitmap before uploading it.
CPU rendering remains selectable and retains the original raster code.

The GPU draws terrain, creep, original SPK stars, GRP unit/building images,
team colors, selection circles, shadows, translucency, cloak fades/shimmer,
hallucination color shifts, building-placement color washes, and visual fog interpolation. The final WPE palette
lookup also runs on the GPU. Transparent coverage has a separate byte, so an
opaque GRP pixel with palette index zero stays opaque. Shadows and alpha effects
use the original indexed lookup tables rather than approximate RGB blending.

Decoded immutable images are uploaded once to bounded texture atlases.
Consecutive compatible draws retain their original order and share a draw call;
overlapping images are not sorted. The atlas budget is 32 MiB. Map/tileset
changes invalidate it. EUD maps conservatively invalidate image caches every
frame because they can modify GRPs and terrain at runtime. Changing to HD
releases Classic atlases; context loss abandons old GL names safely.

Exact legacy fallbacks remain for the in-place byte-offset distortion effect
and textured warp effect. They synchronize only the required indexed region,
run the original drawing operation, then upload its changed pixels. An oversized
fog grid also retains an exact fallback. These do not switch ordinary terrain
or sprite rendering back to the CPU. CPU work still includes game simulation,
visibility decisions, draw ordering, first-use asset decoding, and small UI
overlays; this is not an attempt to run simulation on the GPU.

## Validation

`tests/run_classic_gpu169.py` executes production GLES code against an independent
CPU indexed oracle, including ordered atlas batches, clipping/flips, opaque
palette zero, remaps, alpha-table wraparound, cloak/shadows, fog and fallback,
cache eviction, EUD invalidation, HD transitions, teardown, and a new EGL context.
It passes in optimized and ASAN/UBSAN builds. A fixture of 400 overlapping/flipped
sprites uses three GL draws including initial patch and final palette resolve,
and one image upload. This verifies batching, not a phone FPS gain.

The independent full-engine test uses original game assets and compares complete
CPU/GPU images, including game-state hashes and command queues. See the current
validation reports for its completed cases. Host Mesa is used for exact pixel
correctness; physical Android battery life and GPU speed have not been measured.
