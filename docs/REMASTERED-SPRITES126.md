# Remastered battlefield sprites

The installation importer preserves `images.rel` and extracts normal HD2 animations as private `main_NNN.anim` files. The supplied installation has 868 animation files and 131 image aliases, covering all 999 original image IDs. Two image IDs are texture/transparent sentinels rather than independently drawn objects.

The renderer uses the game’s original image order, animation frame, owner color, visibility and saved fog observations. Selection circles, shadows, projectiles, explosions, scenery, construction images and unit/building bodies use their HD2 artwork. Raw EUD image replacement keeps its original renderer. A legacy 29-file import remains valid without an `images.rel` file.

Each requested animation frame is decoded directly from the intersecting DDS blocks. The cache stores the cropped frame, not an entire animation atlas. Repeated units and image aliases share frames. The decoded cache is limited to 128 MiB and 8,192 entries; a draw pins its frame until it finishes. Compressed files are read-only memory mappings that the operating system can page out. The largest frame in this installation uses 1.31 MiB, compared with 61 MiB for the complete nuke atlas. This prevents mixed groups of units from continually evicting each other’s animation atlases.

Diffuse color and team masks are retained at 2× resolution. Cloaking, additive effects, warp effects and hallucination tint use software effects; they are not claims of pixel-identical retail shaders. Retail normal/specular lighting is not reproduced. Missing or incompatible optional art safely falls back to its original image.

## Validation

`tests/run_remastered_sprites126.py` accepts caller-owned classic MPQs and a completed private import generation. It compares every cropped frame texel against whole-atlas decoding, checks aliases and cache eviction, verifies a legacy 29-file pack, exercises the actual game drawing hooks, checks campaign fog/save/multiplayer behavior, and renders a mixed group of units. Use `--sanitize` for AddressSanitizer and UndefinedBehaviorSanitizer. Captures must be outside the source tree. Test reports contain metadata and hashes, never game artwork.

A stationary scene containing units from all three races was rendered repeatedly without further texture loads after warming the cache. Host timing is not a physical Android frame-rate measurement.
