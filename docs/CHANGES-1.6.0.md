# StarDroid 1.6.0

## Remastered graphics

- Added **App Options → Graphics → Import Remastered graphics**. Select the StarCraft folder containing Data and .build.info, or a ZIP containing both. No manual CASC extraction is required.
- Imports run offline with progress, cancellation, storage checks and validation. A failed import preserves the previous graphics selection.
- Expanded the earlier 29-image preview to the full **999-image catalog**, using 868 animation files and 131 shared-image references from the tested installation.
- Added all eight HD2 terrain sets, creep edges, liquid animation and the space-platform starfield.
- Added imported interface artwork, race consoles, command icons, wireframes, menu art and portraits.
- Added software VP8/VP9 decoding for Remastered videos whose color format is not supported by Android's standard decoder.
- Graphics load as needed instead of keeping the complete set in memory. Classic graphics and earlier partial sprite packs remain available.

[Import guide](REMASTERED-GRAPHICS.md)

## Retained from 1.5.5

- Continue after EUD errors defaults on for new setups while respecting saved preferences.
- Campaign dialogue stays clear of the raised console and minimap.
- Full production queues keep their command buttons visible and colored. Existing queues accept further units while supply is full; production still waits for available supply.
- Group ability checks consider eligible selected units with enough energy, including Dark Archons and Battlecruisers.
- Added larger unit-group icons, fixed control-group borders and stopped Siege Tanks replaying their completion quote when changing mode.
- Carrier Capacity in The Insurgent remains pre-researched as authored by the original mission.

## Compatibility and validation

The application ID and release signing identity are retained. Install over the existing app to keep imported data, settings and saves. The simulation and save formats are unchanged by the graphics work.

The supplied validation records cover the actual installation, import recovery, sprite decoding and caching, campaign/fog rendering, terrain, interface artwork and video formats. Physical Android installation and performance remain untested in this environment.

EUD maps use classic graphics. Lighting and some effects differ from Blizzard's renderer; this build uses the Remastered artwork through StarDroid's rendering engine. Original game data is still required and is not bundled.
