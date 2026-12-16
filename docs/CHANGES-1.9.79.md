# StarDroid 1.9.79 — Scenery at the fog edge

A tree could appear as a strip of branches until a unit moved closer. The ground tile already showed the base, but StarDroid waited for the tile under the tree’s center before drawing its canopy.

StarDroid now checks the whole scenery sprite and draws it through the same soft fog as the ground. Trees and other fixed decorations fade in together. Unit sight, targeting and the positions of hidden enemies are unchanged.

**Updating from 1.9.78** — Install the APK over your current version. Your saves and imported files carry over.

## Verification

- A Classic Ice map reproduced the missing canopy on both the CPU and GPU renderers. Both now draw it as it enters the edge of sight, keep it dimmed in explored fog and hide it in complete darkness.
- The unfiltered footprint check matched 7,808 player decisions across 976 test cases from PC 1.16.1. StarDroid also accounts for neighboring samples used to soften the fog.
- The rendering tests ran on Linux with Mesa. They used original Ice artwork on a test map. Full PC screenshots and physical Android devices were outside this comparison.

[Results](../validation/scenery260.json) · [Build and test](BUILDING.md) · [Previous changes](CHANGES-1.9.78.md)
