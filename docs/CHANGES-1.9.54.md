# StarDroid 1.9.54 · private normal build 235

Continues [1.9.53](CHANGES-1.9.53.md). Saves use schema 50. Earlier saves and replays keep their original pickup rules. Network games require matching builds.

| Case | What changed |
|---|---|
| 522 | Mission crystals, the Psi Emitter, Data Disk, Chrysalis and resource pickups now use the PC game’s 48-pixel search area. A worker just beyond its right or bottom edge no longer gets the item. |
| 523 | Flags use that same boundary. The flag’s own workers stay ineligible. The first eligible worker in the search still wins. |
| 524 | An unclaimed hidden objective becomes visible and checks for a worker on its first idle update. The game no longer moves it away before that check. |
| 525 | A hidden dropped flag starts the correct return countdown. Processing the order previously raised an error. |
| 526 | A passenger with a pending pickup follows the hidden order timer. A neutral passenger already on board returns to the idle order when the timer expires. The ordinary Enter Transport and Bunker Guard paths remain separate. |
| 527 | A passenger drops a newly matched transport immediately if it cannot board. It keeps the requested destination for the next pickup attempt. |

## Verification

[Native tests](../tests/retail235.cpp) passed 48,156 checks. The [PC comparison](../tests/compare235/cargo.py) covers all three workers, 15 items and flags, 100 offsets, and six combinations of owner and unit state. The old search differed in 1,131 of those 27,000 deliberately boundary-heavy combinations. The new search matched every case. Another 2,704 checks compare which worker wins when an SCV, Drone and Probe compete for the same item. The remaining comparisons cover 15 unclaimed hidden items, 10 passenger timer cases and a rejected pickup.

The PC tests execute the original search, worker filter and order code with controlled state. They intercept graphics and transport availability where needed. The native tests also exercise pickup, carrying, release, flag return timing and visibility using the imported archives.

## Additional checks on build 235

The [moving item tests](../tests/compare235/moving235.cpp) cover all 14 non-flag items, both player views and two timing settings. They include scripted flag capture in ordinary and EUD maps. They passed 129,893 checks, with 47,388 restored frames and 128,320 replay frames. The [carried image comparison](../tests/compare235/art.py) runs 135 worker, object and resource combinations with two image modifiers each. The PC routine chooses the image and sets the attachment flags. The test intercepts the graphics allocation.

The [campaign report](../validation/campaign-branches235.json) records unattended runs for all 64 stock missions with normal and Hard Campaign AI. The first pass stopped at an outcome or 56,000 frames. It checked 102,039 saved and subsequent states from 791 reloads. A second pass went up to 97,000 frames with saves every 10,007 frames and checked 69,789 states from 541 reloads. All 78 mission and difficulty combinations that ended before the first limit repeated their outcomes on the same frame. The longer runs revisit earlier frames.

The [extra checks](../validation/expanded235.json) also cover earlier command, casting and boarding cases. A clean rebuild in a separate directory reproduced the six compiled libraries and all 112 uncompressed files inside the signed APK. The clean build used the original source prefix for compiler file paths. Android device behavior and full Windows gameplay still need separate testing.

A third pass used a 171,000-frame limit and a 15,000-frame save interval. It checked 75,465 states across 585 reloads. All 213 comparison windows shared with the first pass had the same end checksum. The 82 mission results from the second pass repeated at the same frames, and 46 mission runs continued to the new limit. No player input was provided.

The older world feedback fixture now samples the minimap at animation frame 13. It previously referenced a removed timer constant. The updated test passed 201 checks.
