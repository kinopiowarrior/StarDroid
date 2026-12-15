# StarDroid test114 checklist

Continues the delivered test113 source. Android build 114 retains save schema 22 and compatible replay/network formats. Current checks are listed in `tests/release_plan114.json`; earlier test reports remain historical.

## This update

- [x] Recognize Blood Bath and other maps using original Blizzard melee triggers in the Melee filter.
- [x] Exclude EUD from the UMS filter. Keep uncertain maps in Unclassified instead of asserting they are pure UMS or melee.
- [x] Recheck old cached classifications without losing date added.
- [x] Rename the map-list button to List options and fit its translated label.
- [x] Give List options, Match Options and EUD options the thumbnail popup's translucent background.
- [x] Remove highlighted hotkey letters from these launchers and their submenu controls.
- [x] Hide Match Options for UMS and EUD matches. New UMS selections do not inherit hidden melee modifiers; saved matches retain their recorded settings.
- [x] Remove the automatic Korean/English note and unavailable-hero explanation.
- [x] Explain expanded larva selection and place its choices below it: selected Hatchery, up to 3; all owned Hatcheries, up to 12.
- [x] Ask for the multiplayer expansion before Player ID, then enter connection selection without asking again.
- [x] Hide units, research and special abilities prohibited by campaign rules. Keep allowed commands grey when only resources, research or prerequisites are missing. Check the original mission rules throughout all campaigns.

## Retained behavior

The previous SCV resume/repair, Lurker unburrow, HUD shielding, text clipping, cursor sizing, zoom lock and complete-prerequisite fixes remain. Map deletion keeps its one-confirmation selected delete and two-confirmation delete-all flow, affecting only app copies.

EUD Korean legacy decoding remains automatic; valid UTF-8 remains supported. Ordinary non-EUD custom maps keep their separate language choice. Wireframe layout, timing profile and continue-after-error settings remain separate EUD options.

Match Options remain available for ordinary custom and multiplayer matches: Hero Mode, expanded larvae, single-larva morphing, starting-worker harvesting and smart casting. New harvesting and smart casting default off. Saves and replays retain their recorded options. Campaigns use classic behavior.

## Validation boundaries

The campaign checks audit original mission availability rules and real native command cards; they do not claim full mission playthroughs. Popup checks execute production Java methods with original fonts in all five interface languages on a host graphics adapter. Native regression checks cover prerequisites and UMS saves, replays and synchronized input. No physical Android or two-phone radio test is claimed.

The test111 community collection remains unchanged. Protected maps can remain unclassified. Explicit EUD command cards and requirement programs remain authoritative.

Keys Movement and Bounce Ball remain skipped. Windows machine code/DLL execution, arbitrary native callbacks/client layouts, unrestricted allocator edits and the previously documented bounded EUD gaps remain outside the agreed target. Original AI retains the native adaptations documented in test112.
