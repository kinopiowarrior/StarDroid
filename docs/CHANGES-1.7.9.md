# StarDroid 1.7.9

Carbot / StarCraft Cartooned artwork can now be imported from the user's own
complete StarCraft installation or extracted graphics archive.

## Options and import

- App Options shows Classic / Remastered radios only when Remastered sprites
  are installed.
- A separate Remastered / Carbot artwork choice appears only after the Carbot
  pack passes import validation. It does not add another in-game switch.
- The selected HD artwork is remembered independently of Classic / Remastered.
  The existing SD/HD switch returns to the chosen artwork, including multiplayer.
- Installed content lists Carbot when available. Re-import the complete Data
  folder with its matching .build.info to add assets older versions discarded.
  ZIP, RAR, split RAR and folder import use the same validation.
- Missing or unsupported optional Carbot content does not enable its option.
  Imports retain the existing transactional publication and rollback behavior.
  Carbot presentation data never replaces Classic gameplay tables or scripts.

## Rendering

The importer builds an immutable Carbot view with its sprites, terrain, lighting,
foliage, menus, consoles, portraits, command icons and wireframes. Shared files
use hard links where supported, with bounded copying as a fallback. Manifest
duplicates and aliases are resolved; intentionally absent shadow images remain
absent instead of falling back to Classic or normal Remastered art.

Carbot's different console dimensions have dedicated layout handling for all
three races, compact and enlarged group displays, portrait openings, command
buttons and the Menu hit region. Classic and normal Remastered layouts retain
their existing geometry. Switching styles retires graphics caches between frames
and refreshes UI artwork while preserving menu and playback state.

Some supplied assets are intentionally shared. The tested installation has the
same group/transport wireframes and static chapter illustrations in both HD
styles; the existing HD story videos and caption behavior are retained.

## Compatibility and validation

Install over 1.7.8. Engine/replay140, Nearby140, Room88 and save schema22 remain
unchanged. Graphics choice is local; Classic, Remastered and Carbot clients can
share a match when their gameplay data and protocol match. Existing EUD graphics
restrictions remain in force. Cache limits use the existing HD memory profile;
switching to Classic releases HD caches.

Current reports and exact source bindings are in NATIVE-BUILD.json. Tests use
the caller-owned StarCraft 1.23.10.13515 assets, production import/readers and
rendering code, host Android widget/Canvas adapters and Mesa software GLES.
They cover optional data handling, settings persistence, actual sprite/terrain
decoding, style handoff, all-race HUDs, story asset routing and matching native
simulation during rendering switches. Both Android native architectures are
rebuilt, and the APK keeps the established signing key and 16KiB alignment.

This is not a physical phone, live wireless multiplayer, whole-campaign or
handset performance certification. No original artwork, gameplay data or
private signing key is included in the source archive.
