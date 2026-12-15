# StarDroid 1.7.8

Android build140. Install this version on every multiplayer device. Engine and
replay version140, Nearby140 and Room88 replace the previous versions. Save
schema22 remains unchanged; existing imports, settings and saves are retained.
Earlier replays require their matching app version.

## Graphics and menus

- Restore local Classic/Remastered switching in multiplayer. Graphics selection
  does not change simulation state or the peer's graphics choice.
- Hide graphics-mode controls, including the App Options radio group, when no
  usable Remastered graphics are installed. The existing EUD graphics restriction
  remains in place. CPU/GPU renderer controls are separate.
- Move App Options above Credits in the Remastered main menu.
- Remove Graphics diagnostics from App Options and in-game Video Options, and
  remove the multiplayer diagnostics button. Keep specific file and state
  mismatch errors.
- Replace the opaque connection-panel asset and use the matching lobby layout.
  Correct player rows, map/options regions and chat positions.
- Anchor button right/bottom caps at the actual edge, including campaign mission
  OK/Cancel controls whose widths are not multiples of eight.
- Use the original imported StarCraft arrow for the extra selection button:
  Classic GRP with nearest-neighbor sampling, or Remastered DDS artwork. Center
  the visible cursor rather than its transparent canvas.
- Give transport cargo slots priority over the Detector/status tooltip when
  tapping an occupied cargo icon.
- Handle missing map metadata during filter changes without dereferencing it or
  treating a stale selection as a valid map.

## Briefings

- Show the assigned player's briefing before fresh multiplayer UMS/EUD matches.
  Start marks a player ready; simulation waits for all players and the countdown.
  Saved multiplayer games resume directly.
- Handle cancellation, disconnection, pause and old readiness messages without
  starting a partial or stale briefing round.
- Fix Enslavers text playback: portrait speech duration no longer blocks the
  next briefing instruction. Explicit script waits still apply.

## Normal AI

- Build two Barracks and two Factories, with a balanced Terran combat mix.
  Count deployed support units toward their quota so Ghosts/Medics do not
  continually displace the regular army.
- Correct SCV construction ownership so a staffed site is left alone and an
  abandoned building can resume. This prevents unfinished supply construction
  from stalling production.
- Reserve transport research resources for stranded Zerg armies and use two
  assault transports on Normal. Single-worker ferries remain unchanged.
- Keep authored campaign and Original AI profiles intact.

## Remastered installation imports

A complete installation containing `Data` and `.build.info` can now provide
Classic game data as well as Remastered graphics. This includes converted menu
layouts, original artwork and fonts, Classic movies/portraits, music and campaign
content available in that installation. A graphics-only prepared pack still
works, but cannot supply files it does not contain.

Fresh installations receive deterministic Classic archives. Existing complete
core archives and custom patches are preserved. A partial core set is not
silently mixed with a different version: import matching game data to complete
that set. Missing campaign/media content can be added while existing content
is retained. Imports stage and validate content before committing it.

Original SD WebM clips use a separate bounded Classic cache: 8MiB of decoded
frames and 16MiB of compressed data, with at most eight active decoders. Existing
SMK clips take priority. Classic mode still releases Remastered caches.

Modern Classic tilesets use 32-bit VX4EX references. These are loaded without
truncating high tile indices; legacy VX4 assets retain their old path. The Java
map thumbnail reader supports the same extended format.

### Import limits

- The tested Remastered installation does not contain the original SMK cinematic
  files. It does not install those cinematics; existing cinematic imports remain.
- A newly converted core is not byte-identical to legacy MPQ archives. Multiplayer
  devices still need the same core data. Import the same complete source on fresh
  devices, or use the same existing game-data set on both.
- EUD maps that directly read/write the old 16-bit VX4 memory layout cannot use
  a CASC-derived VX4EX tileset. They receive a specific
  unsupported-data error. Ordinary terrain rendering and legacy-data EUD access
  retain their supported behavior.

## Validation and remaining report

Tests use real imported artwork, the supplied Enslavers maps and Crash Sites,
host-side Android adapters and CPU/software GLES native rendering. Exact current
reports and source hashes are recorded in `NATIVE-BUILD.json`.

The Crash Sites black rectangles were not reproduced through camera movement,
fog transitions, cache eviction or graphics switching. No screenshot-specific
fix is claimed. A save/replay from an affected current build would help locate
that remaining report.

Both Android ABIs are rebuilt and release signing continuity is checked. Physical
phone gameplay, hardware GPU performance and a complete campaign playthrough
have not been tested in this environment.
