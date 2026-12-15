# Imported single-player scenario chains (test112)

Ordinary action41 (`Set Next Scenario`) now follows its named map after a solo
UMS victory and dismissal of the results screen. The next map receives its own
player slots, races, forces, briefing and saved per-map EUD preferences. Match
speed and the selected game edition carry forward. CPU difficulty is preserved
as a preference; map-authored UMS AI still controls the simulation.

Resolution uses imported source filenames, never the CHK display title. Imports
continue to store complete unchanged MPQs under SHA-256 names. A bounded
`.names112` sidecar retains original ZIP paths and alternate names of identical
content; existing `.name` imports remain supported. Matching accepts case and
slash differences, normalizes dot/parent segments and Unicode NFC, tries the
current import directory and exact authored path, then a unique basename.
Paths are comparison keys only: resolution never opens an authored filesystem
path, downloads a map or imports an uninstalled file. Different imported maps
with the same matching filename are rejected as ambiguous. A missing or
ambiguous successor returns to the map screen with an explanation.

Save metadata stores the source filename alongside the existing presenter
`next` field. Older saves can recover their imported identity from the exact
saved MPQ content hash; unique filename matching still works if no prior import
identity remains. Defeat, draw, unfinished games, replay playback and
multiplayer never launch a successor. The installed original-campaign catalog
flow remains separate and unchanged.

Primary references:

- Blizzard StarEdit FAQ, multiplayer Set Next Scenario limitation:
  https://classic.battle.net/scc/faq/other.shtml
- scmJS trigger-author reference, Set Next Scenario:
  https://docs.scmjs.dev/triggers/actions/#set-next-scenario

Validation is in `validation/scenario-chain112.json`. The tests execute real
import/metadata resolution, NativeCampaign action41 polling/save/restore, and
production NativeSurface transition methods with isolated UI/native-launch
adapters. They retain the historical map-import tests. This is not a physical
Android or a complete user-map campaign playthrough receipt.

The retail 1.16.1 static review confirms that the custom-map path takes the
current map's directory, appends the authored successor text verbatim, and
passes that filename to the archive loader. It does not append `.scm` or `.scx`.
`validation/scenario-chain-reference112.json` verifies eight compact byte/address
witnesses against executable SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
This is static reference evidence, not a retail execution test. Test112's unique
basename fallback is an explicit adaptation for older flattened imports.
