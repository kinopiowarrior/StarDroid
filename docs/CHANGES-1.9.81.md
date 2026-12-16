# StarDroid 1.9.81

Build 262 fixes two single-player cheat issues. You can install the APK over 1.9.80 and keep your existing imports.

## Unlimited supply

Enabling **Unlimited supply (200)** in a single-race match used to show three counters. The HUD now keeps your main race visible and adds another race only while it uses or provides supply. For example, a captured worker adds its race’s counter even if you have no supply buildings for that race. Production limits, scenario caps and observer views are unchanged.

[Original report #33](https://github.com/kinopiowarrior/StarDroid/issues/33)

## Radio Free Zerg

Open **App Options → Installed content** to check the song separately from regular music. If it’s missing, import your original `BroodWar.mpq` or a Remastered installation containing the track.

In a single-player Brood War game as Zerg, the Cheats menu and the typed `radio free zerg` command now require the imported song. StarDroid checks the Brood War music bundle first, then the base music bundle. If neither copy can play, your current music continues.

## Verification

- Reproduced the three-counter issue with all three starting races in 1.9.80. Build 262 passed 53 supply checks and 235 existing HUD checks, including replay and scenario cases.
- Imported the original song, tested both music bundles, and decoded and mixed the track at 48 kHz. Also checked ordinary music without the song, a missing audio block, archive replacement and removal.
- Checked the App Options labels, menu and typed command with host UI test doubles. The music controller tests covered all 64 campaign entries in both music layouts.

These tests ran on Linux. Physical Android playback and screen layout were not tested.

[Run the tests](BUILDING.md#test-the-supply-hud-and-radio-free-zerg) · [Previous update](CHANGES-1.9.80.md)
