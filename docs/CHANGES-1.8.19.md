# StarDroid 1.8.19

- Fixed replay selection frame alignment in Classic and Remastered. HD panels
  retain their authored extent; Import, Export and Delete use framed buttons.
- Fixed results to use the HD artwork/font path, lighter dark glass and a lower
  elapsed-time footer. Widescreen artwork keeps its intended proportions.
- Observer errors use the normal translucent red menu dialog.
- Entering Observer preserves existing computers and adds only enough to reach
  two. Returning to Player moves a computer into a free slot when possible;
  capacity alone can require removing one. Eight-start maps retain the observer
  participant limit; older eight-computer observer saves remain readable.
- Player colors, bot difficulty and standard game speed persist across menus,
  matches and app restarts. Remote lobbies, saves and replays cannot overwrite
  these defaults. UMS retains map-authored player rules.
- Added Show FPS in App Options and in-game Video Options. It is off by default
  and measures successful frame presentations in all graphics modes.
- Fixed an Original-skirmish supply deadlock found in natural bot matches.
  After mineral depletion, an unpaid Depot/Pylon order with no worker progress
  for 480 simulation frames is released so the stock spending system can retry.
  Paid construction, workers making progress and other AI modes are protected.

The recovery is restricted to Original non-UMS skirmishes. Stock AI scripts,
campaign/UMS behavior and the renderer remain unchanged. Survey details and
limitations are in ORIGINAL_AI161.md.

New simulation and multiplayer compatibility are 161; all multiplayer devices
must update. Save schema 25 reads older saves. Existing 1.8.18 replays retain
their original behavior through an explicit 160 playback profile. The earlier
graphics import-generation check stays in place; 1.8.19 does not demand another
refresh from installations that already completed it.

See PERFORMANCE-1.8.19.md for zoom-out optimization candidates and why Turnip is
not a drop-in driver upgrade for the current OpenGL ES renderer.

Validation includes original Classic assets and representative HD fixtures.
The reporter's complete imported HD pack and a physical phone were unavailable;
exact device rendering, live wireless play and phone FPS remain unverified.
