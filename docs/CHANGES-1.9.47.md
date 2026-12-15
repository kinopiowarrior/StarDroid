# StarDroid 1.9.47 · private normal build 228

This continues [1.9.46](CHANGES-1.9.46.md). Older saves and replays keep their original rules.

| Case | What changed |
|---|---|
| 438 | The campaign Enter Bunker command measures from the passenger’s center to the Bunker’s center. |
| 439 | Enter Transport uses center distance when comparing carriers with different footprints. |
| 440 | Enter Bunker tests the nearest building first, including when an unusable one blocks a farther option. Enter Transport searches eligible carriers. These cases were affected by the distance calculation. |
| 441 | Equal distances use the four-way spatial search order. |
| 442 | AI-created cloaked units keep the initial detection mask until the scheduled visibility update. This covers Ghosts, Wraiths and their six hero variants. |
| 443 | Preplaced units and units created with scenario properties preserve their detection timers. Reapplying the initial cloak leaves an already detected unit alone. |
| 444 | Units created underground enter the settled cloak state without forcing a premature detection pass. |
| 445 | Burrow and Spider Mine effects use the PC settled sprite modifier on eligible layers. Specialized layers retain their own effect. Unburrowing clears it. |
| 446 | When a unit cannot be placed after creation, the scenario now shows the localized seven-second map warning. The existing placement rejection remains in force. |

## Checks

The isolated PC boarding routines and the native engine saw the same three units, including the ordered spatial index for both axes. The previous build differed in 65 Bunker and 210 general transport trials. All 9,360 trials agreed after the change. The cases include invalid and disabled carriers, uncompleted units, burrowed passengers and distance ties.

All 1,604 tower orders and error results matched without changes to those commands. These tests cover the Missile Turret, Spore Colony, Sunken Colony and Photon Cannon. A separate PC run covered all 228 unit type lookups for cloaking and 228 combinations of image rules and timer values. The native suite checked the two creation paths, the eight AI spawn types, in-game changes to Burrow and placement failures.

Use the [1.9.45 fixture prerequisites](../tests/compare226/README.md). Run **bash tests/compare228/reproduce.sh /path/to/core /path/to/StarCraft.exe** from the prepared source root. These are controlled PC code and engine tests. They do not run the full Windows client. The save schema is 43. Multiplayer requires matching builds.
