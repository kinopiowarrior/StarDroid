# StarDroid 1.7.5

Android version code 137. Install over the previous release. Existing imported
game data, graphics packs, settings and schema-22 saves remain available.

## In-game interface

- Rebuild the Remastered Terran, Protoss and Zerg console from its own artwork.
  The HD console no longer inherits Classic artwork or Classic transparency cuts.
- Keep production queues and unit information within the authored center panel.
  Compact selections retain the race's side decoration. Large selections use
  one row inside the expanded panel.
- Use smooth Remastered fonts for game messages and HUD text as well as menus.
  Classic keeps its original bitmap fonts and pixelated selection cursor.
- Preserve the placement ghost through focus changes, canceled touches and
  stale releases. Only an explicit Build or Cancel completes placement.
- Put Controls guides last in the Controls menu.

## Campaign presentation

- Move the entire Classic briefing Replay assembly, including its support.
- Keep Start idle and hover animations on the same timeline in both graphics
  modes. HD transitions wait for the matching animation frame to be ready.
- Draw the imported Remastered campaign-selection border at the screen edges.
- Fill the Remastered splash screen with the artwork. Scroll readable green
  text inside a translucent box near the bottom, with fixed art geometry and
  font size. Classic splash presentation is unchanged.

## Campaign AI

The port's supplemental base-defense fallback repeatedly recruited distant
campaign units after damage. The first Brood War Protoss mission does not script
that response. Built-in campaigns and scripts marked as campaigns now retain
their authored orders instead of receiving that fallback. Local retaliation,
explicit defense compositions and scripted attacks remain active. Custom
skirmish defense remains available.

This changes simulation behavior. Multiplayer requires updated peers
(Nearby137, Room87). Earlier StarDroid replays require the app version that
recorded them. Save files retain schema22.

## Rendering performance

Zooming out reveals more terrain and units. The renderer already culls outside
the visible viewport. This release removes redundant CPU HD terrain work and
uses exact packed fog arithmetic without increasing cache limits or changing
rendered pixels. The GPU path also skips lighting work for terrain outside all
active lights. See current validation reports for measured host results.

Host captures and software GLES checks are not measurements of phone FPS,
driver behavior, power, or thermal limits. Remaining GPU work also grows with
the visible world area. Physical-device testing is still required.
