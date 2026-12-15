# StarDroid 1.8.18

- Original skirmish workers recover mining after their home minerals run out.
  Worker ownership stays with the original town so its script does not recruit
  a replacement for every transferred miner. Completed owned mineral lines are
  preferred; reachable unclaimed fields provide a fallback when those run out.
  Existing gas buildings are staffed across towns, exhausted gas can be
  replaced through paid construction, and spent towns stop recruiting workers
  for vanished mineral lines. A spent town can still produce one paid builder
  for an unmet construction goal when it has no local worker. Blocked,
  unstarted Probe placements can retry.
  Original scripts still control attack timing and army composition.
- Statistics replaces Restart in the replay controls and pause menu. The
  statistics window no longer has a Watch player button; existing player-view
  controls remain available.
- Observer is selected through the race menu and appears as the first roster
  row. The separate Local Player toggle is removed. Smaller maps can show the
  observer plus all their combat slots; eight-slot maps allow at most seven
  combat players. Existing eight-computer observer saves remain loadable.
- Replay browser panel sizes, converted control roles and input targets use
  consistent logical bounds in Classic and Remastered. Original-size menu
  artwork stays unchanged. Save Replay is beside OK on the results screen.
- Observer and neutral draw results use menu music instead of falling through
  to Terran gameplay music.
- Older installed Remastered/Carbot packs require a one-time data reimport
  before playing. The check follows the installed extraction revision, not
  every future app version. It also applies when Classic mode uses those
  imported assets. Original MPQ-only installations remain usable.
- Import success is recorded only after validation and commit. Cancelled or
  failed imports do not bypass the requirement. Existing profiles, saves,
  campaign progress and settings are preserved. Full-installation-derived
  packs require a complete installation refresh so a sprites-only archive
  cannot remove their corrected Classic and language assets.

Zoomed-out rendering was investigated without changing the release renderer.
See [the measurements](PERFORMANCE-1.8.18.md). Private test prototypes reduce
empty-terrain submissions and use bounded uploads; a larger warmed cache alone
made no difference in the measured scene. Full retail HD artwork and phone
frame rates were not available for this investigation.

Simulation, recorded replays and wireless compatibility are build160. All
multiplayer devices must update together. Save schema remains24; existing
older-save readers are retained. Older StarDroid recordings keep their existing
exact-engine compatibility rule. No live multiplayer observer role is added.

Validation details and scope are in ../VALIDATION.md and validation/*160.json.
The signed package contains rebuilt arm64-v8a and x86_64 native libraries.
Physical Android and live wireless testing were not performed here.
