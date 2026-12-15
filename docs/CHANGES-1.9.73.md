# StarDroid 1.9.73

This update builds on 1.9.72, which corrected campaign attack staging and the earlier bunker and turret script delays. It keeps the improved skirmish AI.

## Campaign

- Lurkers placed underground can now wait for the ambush and fire from their position. Other burrowed defenders respond to visible targets and can hide again. This restores the opening handover in True Colors.
- Map defenders start with guard posts. Towns count local units and occupied bunkers when requesting reinforcements. A guard sent elsewhere leaves a vacancy. The AI pays to train a replacement and waits after a guard dies.
- Reinforcements move toward the threatened region. Troops assigned to that region can occupy its bunkers. Preplaced siege tanks can switch to mobile mode when reassigned even if the owner lacks the normal player command.
- Carriers and Reavers replenish ammunition on individual order timers. In Omega, the first 11 interceptor and scarab production events match the reference through frame 625.
- Attack parties can call on eligible guards when short of units. The first staging phase in First Strike now clears 279 frames ahead of the reference, improved from 775.

## Stability and menus

- Fixed a crash when an area effect killed the worker carrying a mission item. The game now finishes gathering the affected units before damage can put the dropped item back on the map.
- The campaign list explains when maps are missing or progress is locked. Import actions and instructions share a scrollable panel on short landscape screens.

## Updating

Install over the standard 1.9.72 Android build. Both versions have the same application ID and signing certificate. Use the same build on all devices in a multiplayer game. Save format 66 is unchanged. Existing saves retain their current world. Restart a mission to get all opening assignments. Older replays retain their earlier campaign behavior.

## Remaining differences

Live PC comparisons still show different production orders, resources, random sequences, army composition, region choices and combat timing. In particular, the corrected opening in The Trump Card can still leave Kerrigan alive substantially longer than on PC. The matching attack selector checks start from a shared decision state. A PC and an Android game played independently can reach different states. See tests/compare254/README.md for the measurement limits.
