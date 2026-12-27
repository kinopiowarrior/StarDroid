# StarDroid 1.9.83

Build 264 fixes a crash in Brood War Zerg mission 4, *The Liberation of Korhal*. Install the APK over 1.9.82 to keep your saves, imported files and settings.

## Minimap alerts

A placement warning or a building completion alert could end the match and return you to the title screen with a `vector` error. The first frame of the alert is 128 pixels tall. On Korhal, the map inside the minimap is only 32 pixels tall.

StarDroid now draws each alert in a separate buffer and copies just the part that fits on the map. This also keeps pings aligned at the edges of other maps. Building rules, game saves and the multiplayer protocol are unchanged.

## Verification

Using the original campaign on a Linux host, we reproduced the error in 1.9.82 by trying to place a Spawning Pool over a Hatchery at frame 262. A separate run with a valid site reproduced it when the pool was almost finished.

With the fix, both runs continued past completion. All 3,240 pixel comparisons passed across six minimap shapes, nine positions, three alert colors and 20 animation frames. We haven’t tested this fix on a physical Android device.

[Run the tests](BUILDING.md#test-minimap-alerts) · [Previous update](CHANGES-1.9.82.md)
