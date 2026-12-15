# StarDroid 1.8.20

- Replay Import, Export and Delete now share a List options popup matching the
  Custom Game menu. Delete confirmation returns to the popup.
- Corrected Remastered results frame, table, heading, elapsed time and footer
  alignment. Artwork, labels and input targets use the same coordinate mapping.
- Made Classic results panels more transparent, including previously imported
  converted artwork whose dark center was opaque. Corrected future score-palette
  conversion without requiring another complete data import.
- Observer end screens say Results and use victory artwork/music for a winner;
  the presentation race does not alter match state.
- FPS is at the top center of the physical screen, including letterboxed views.
- Successful imports bring accepted maps into view and select one. Packs that
  need Brood War switch that browser after import, with an explanation. The
  normal StarCraft filter still excludes Brood War maps. Import results identify
  duplicate copies and rejected members. There is no 31/32-map collection cap.
- Added Test optimizations in App Options and Video Options. It defaults off.
  GPU experiments reduce unnecessary terrain/star/texture work and lower world
  rendering density at wider zoom. HUD and menu resolution remain unchanged.
  See PERFORMANCE-1.8.20.md for behavior, measurements and limitations.

AI, simulation, save and replay rules are unchanged from 1.8.19. Multiplayer
retains protocol 161 and compatibility with 1.8.19. Schema 25 saves and the exact
160/161 replay profiles are retained. Existing game-data refresh rules remain;
an already-current import does not need another refresh for this release.

No physical-phone or live wireless test was available. Results checks include
original Classic files, the converted Classic path and deliberately different
HD frame layouts; they do not prove every imported HD pack. The user's exact
map ZIP was not attached, so its particular rejected member is unknown.
