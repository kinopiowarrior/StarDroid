# StarDroid 1.8.21

- Remastered results attach to the left edge of the game viewport. Elapsed time
  joins the main panel, leaving Save Replay and OK as the two footer buttons.
- Observer victory artwork and music use the winner's race. Elimination results
  expose surviving allied players when the game has no explicit victory row.
  Without a clear winner, the fallback chooses only a race present in the match.
- The Load Replay preview frame sits above OK in Remastered layouts. Classic
  preview placement and the existing List options menu remain intact.
- Added **Test lighting optimization**, separate from **Test optimizations**.
  It is off by default and remembered between launches.

## Trying the lighting test

Enable **GPU rendering** and **Enhanced lighting & effects**. Toggle **Test lighting
optimization** in App Options, or open Video Options → Test optimizations →
Lighting test. Leave the older Test optimizations option off when comparing the
lighting change alone. Compare the same scene, camera position and zoom with
Show FPS enabled.

The test computes directional point-light fields once per frame on a coarse grid,
then reuses them across nearby terrain and sprite pixels. This removes repeated
point-light loops from those pixels. Unit textures, silhouettes, the world target,
sun/material detail and the HUD retain their existing resolution.

Dynamic glows can look softer. Combined point-light direction and material-depth
approximations can change local highlights and reflections. Unsupported shader or
floating-point framebuffer support uses the normal lighting path. The test does
not alter simulation, AI, save, replay or multiplayer rules.

Measurements and test limits are recorded with the build's validation. Host GPU
work reduction is not a phone FPS guarantee. The normal lighting path remains
available by turning the test off.
