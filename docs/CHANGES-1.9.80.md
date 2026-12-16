# StarDroid 1.9.80

Build 261 fixes three display issues.

- **Map edges.** Trees, decorations and other sprites anchored on the bottom row can now appear. Drawing previously ended one row early.
- **Fog while scrolling.** The fog filter now reads enough terrain beyond the screen to keep the shading steady when you pan. This does not change what a unit can see.
- **Ashworld.** CPU and GPU rendering now apply the same gradual cutoff to the heat shimmer. This prevents small color jumps when the sampled texture falls right on the threshold.

The game simulation and network protocol are unchanged. The APK uses the existing StarDroid signing certificate. Game files are imported separately.

## How to verify

The [test runner](../tests/run_scenery261.py) builds maps from the original terrain tables. Run it with the [build instructions](BUILDING.md#test-all-eight-tilesets). The [results](../validation/scenery261.json) include counts and file hashes.

The tests cover all eight tilesets in Classic, Remastered and Carbot, on the CPU renderer and the OpenGL ES renderer. They compare 27,255 terrain tile images across four fog states and test 321 scenery placements from four directions. Each map also has a copy of a decoration on its first and last rows.

All 48 combinations passed. The PC 1.16.1 comparison matched 33,488 exploration decisions before StarDroid applied its soft fog. The pixel comparisons were between StarDroid’s two renderers.

The tests ran on Linux. Mesa llvmpipe ran the OpenGL ES shaders in software. These tests did not cover phone performance or physical Android GPU drivers.

[Previous fixes](CHANGES-1.9.79.md)
