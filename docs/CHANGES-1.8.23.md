# StarDroid 1.8.23

- With GPU rendering enabled, lava/heat distortion and animated terrain decorations use cached textures and GPU effects.
- Remastered GPU visual fog shading uses a compact grid instead of rebuilding every fog pixel on the CPU.
- Opaque HD terrain avoids redundant Classic drawing where the original fallback pixels are not needed.
- HUD, minimap and text-layout preparation reuse unchanged state instead of rebuilding it every display frame.

The original CPU/fallback paths remain available. Game rules, AI, logical visibility, saves, replays and multiplayer compatibility are retained.
Host regression tests check output and workload; no phone FPS gain is claimed.
