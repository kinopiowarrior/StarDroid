# EUD test build 107

This build continues from the delivered test106 source. It moves
map-specific controls next to the selected map and records concrete future
acceptance requirements for the unresolved original-map cases.

## Map options

For detected EUD maps, the button above the thumbnail opens an EUD options
popup with the existing Classic/Modern choice and map-text language. Ordinary
maps hide that EUD button and keep text-language access in the map-info popup
opened from their thumbnail. Uncertain maps keep EUD options accessible.

The existing saved text-language preference is retained. It is shared across
custom maps, not a new per-map preference. The app/interface language and game
archive language remain separate. Legacy Korean maps can use Korean decoding;
valid UTF-8 is still decoded first.

Pre-launch classification follows the current engine's EUD admission rules.
It does not claim to recognize every possible custom extension or client layout.
The selected map's preview must load successfully before its options are offered.

Language changes refresh the map title, description and team names immediately.
They also refresh an already prepared lobby's text presenter while other players
are still connecting. The selected roster and synchronized game state remain
intact. Only the host can change a multiplayer compatibility profile; a resumed
match keeps its saved profile. Language remains local to each device.

## Compatibility limits

No justified native correction for the remaining Keys Movement or Bounce Ball
case has been established. They remain open. The [future-work document](EUD_DEFERRED_IMPLEMENTATION107.md)
records the missing evidence and separates larger features for later work.
Original maps and their triggers are unchanged.

The [solo-trigger audit](EUD_SOLO_AUDIT107.md) also records the original Korean
Zombie and Sniper Sanctuary terminal rules. It is static evidence, not a new
solo compatibility pass or a proof that every terminal state is intentional.

Old affected Single Dark Defense saves with the collapsed test105 string table
still require a fresh match. Existing dialogue already stored as Unicode keeps
its saved text; newly decoded content uses the selected text language.

## Validation and release

All six current-source reports pass their defined checks:

| Report | Verified scope |
| --- | --- |
| EUD options UI | 902 executed checks, eight prepared-lobby cases and 16 rendered captures; preview refresh, preference preservation, host permissions, ordinary/non-UMS access and rollback. |
| EUD detection | 375 Java assertions and 148 native-admission comparisons: 39 synthetic cases, all 107 retained maps and two ordinary bundled maps. |
| Native text/audio | 560 checks across 14 table cases, actual PCM/alias handling, 128 saved-continuation frames and 160 replay plus 160 viewpoint frames. |
| Genuine older saves | 15 real schema15–18 saves, including three exported by delivered test106; 257,711 checks, 5,400 continuation frames and 32 player-remap restorations. |
| Protocol | 435 mixed/current-build checks and 84,909 retained Room checks; 122 Room and 152 Nearby simulation frames. |
| Bounce diagnosis | Six contexts, 240 probe checks, 48 startup replay frames and six restored continuations reaching the same documented placement rejection. Bounce compatibility remains false. |

The UI gate runs production rendering and callbacks with the real imported
fonts on host Canvas. Android keyboard dispatch is source-checked; transport and
preference storage use test doubles. See [the UI validation notes](EUD_OPTIONS_UI107.md)
and [detection limits](EUD_DETECTION107.md).

The native simulation rules and save schema18 are unchanged in this cycle.
Room protocol76 is retained; the Nearby build check advances to107. Use the
same build on every multiplayer device.

The [checklist](EUD_CHECKLIST107.md) distinguishes completed work from remaining
map/device testing. Historical test105/test106 reports retain their original
build and scope. These targeted checks do not establish a fresh full gameplay
corpus, physical phone/radio validation or complete winning playthroughs.

## Release files

The APK contains fresh ARM64 and x86-64 builds, signed with the delivered
test106 certificate and verified for 16 KiB alignment. The source ZIP includes
the changes, reproducible build/test scripts and current evidence. The separate
map pack retains all 107 existing maps byte-for-byte; no maps are added or
rewritten in this cycle. Original game archives, executable reference bytes,
private test captures and signing material are not included.
