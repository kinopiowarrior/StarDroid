<img src="docs/artwork/pylon-launcher.svg" align="right" width="88" alt="StarDroid pylon">

# StarDroid

Play StarCraft and Brood War on Android with Classic, Remastered or Carbot graphics.

**[Download 1.9.83 APK](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.83/StarDroid-1.9.83.apk)** · [Release notes](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.83) · [Player guide](docs/PLAYER-GUIDE.md) · [Discord](https://discord.gg/F2FnjUrtQ)

Android 8.0+ · ARM64 and x86-64 · Build 264 · Requires your own StarCraft files

## What’s new in 1.9.83

- **The Liberation of Korhal** — A blocked building placement or a Spawning Pool completion alert could send you back to the title screen with a `vector` error. Both cases are fixed.
- **Minimap alerts** now stay inside the map, even on very wide or tall maps.

[Update details and tests](docs/CHANGES-1.9.83.md)

## Earlier fixes

- **[1.9.82](docs/CHANGES-1.9.82.md)** fixed pinch zoom drift, camera jumps at map edges and mouse wheel zoom. Thanks to [nl-saw for #35](https://github.com/kinopiowarrior/StarDroid/pull/35).
- **[1.9.81](docs/CHANGES-1.9.81.md)** fixed extra supply counters and made Radio Free Zerg available only when the song is installed. Check **App Options → Installed content** for the song.
- **[1.9.80](docs/CHANGES-1.9.80.md)** restored scenery on the bottom row, stabilized fog while scrolling and matched Ashworld heat shimmer more closely across CPU and GPU rendering.
- **[1.9.79](docs/CHANGES-1.9.79.md)** fixed trees appearing cut in half at the edge of fog.
- **[1.9.78](https://github.com/kinopiowarrior/StarDroid/issues/29)** reduced excess debris on Remastered Badlands and Space Platform maps.

## What’s new in 1.9.77

- **Campaign attacks** — All three enemies in *Omega* can launch their planned waves. Attack groups can move out on schedule even when a few units are missing.
- **Base defenses** — Guards reinforce threatened areas, bunkers get staffed and scouts resume patrols. Workers keep mining in *Eye for an Eye*, and burrowed Lurkers ambush enemies in *True Colors*.
- **Gameplay and stability** — Improved pathfinding, transports, spell targeting and match scoring. Fixed a crash when a worker carrying a mission item died to an area effect.
- **Graphics and audio** — Improved cloaking, burrow effects, Remastered lighting, sound loops and fades.

[Full 1.9.77 notes](docs/CHANGES-1.9.77.md) · [Earlier updates](docs/RELEASE-HISTORY.md)

## Install

**Updating?** Install the APK over your current version to keep your saves, imported files and settings.

For a first install, open **App Options → Import game files** and choose your game data.

| Installation | What to import |
| --- | --- |
| Remastered | Select the folder or ZIP/RAR containing both `Data` and `.build.info`. Carbot appears when its artwork is installed. |
| Classic | Select `StarDat.mpq`, `BrooDat.mpq` and `Patch_rt.mpq`. Add `StarCraft.mpq` and `BroodWar.mpq` for campaigns and movies. |

## Features

- **Single player** includes the StarCraft and Brood War campaigns, skirmishes, Hero Mode and replays.
- **Controls** support touch, mouse and keyboard, or a gamepad. Adjust zoom, widescreen layout and group icons.
- **Multiplayer** works over Bluetooth, Wi-Fi Direct and LAN. Use the same app version across Android devices. See [PC LAN setup](docs/remastered-pc-lan.md) for supported Remastered matches.
- **Custom maps** include UMS support and common EUD support. Import `.scm`, `.scx`, ZIP or RAR files. Some EUD maps need features only available on PC.

## Source and support

[1.9.83 source ZIP](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.83/StarDroid-1.9.83-source.zip) · [SHA-256 checksums](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.83/StarDroid-1.9.83-SHA256SUMS.txt) · [Report a bug](https://github.com/kinopiowarrior/StarDroid/issues/new/choose) · [Contribute](CONTRIBUTING.md)

[Build from source](docs/BUILDING.md) using this repository. Game data is supplied separately.

---

StarDroid is an unofficial fan project by **ToadWarrior**, built with [OpenBW](https://github.com/OpenBW/openbw) and [community projects](THIRD_PARTY.md). Blizzard Entertainment owns StarCraft and Brood War and has no affiliation with this project. StarCraft Cartooned artwork is by Carbot Animations.
