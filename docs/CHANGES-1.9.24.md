# StarDroid 1.9.24

- With CPU rendering selected, the main menu draws directly to Android’s hardware Canvas. The game opens its battlefield graphics compositor on entry to a match. GPU mode keeps its existing graphics startup sequence.
- The title font reads the Classic palette without building a second menu-sized bitmap. Menu preparation can run while Android draws the imported title.
- The main menu opens its idle animations first and opens each hover animation when you first use it. Installed HD battlefield sprites wait until gameplay.
- English text skips loading the bundled translation table. Classic installs can reuse the detected languages on later launches. Changes to the imported archives invalidate the cached result.
- Diagnostics includes startup times for the current session, from Activity creation through “Tap to continue.”
