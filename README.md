<img src="docs/artwork/pylon-launcher.svg" align="right" width="104" alt="StarDroid pylon icon">

# StarDroid

**StarCraft and Brood War on Android, with Classic, Remastered and optional Carbot graphics.**

**Latest release · 1.9.77 (build 258) · Android 8.0+ · ARM64 and x86-64**

[Download APK](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.77/StarDroid-1.9.77.apk) · [Release notes](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.77) · [Developer source ZIP](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.77/StarDroid-1.9.77-source.zip) · [Discord](https://discord.gg/F2FnjUrtQ)

## What’s new in 1.9.77

- **Campaign attacks** — All three enemies in *Omega* can launch their planned waves. Attack groups can move out on schedule even when a few units are missing.
- **Base defenses** — Guards reinforce threatened areas, bunkers get staffed and scouts resume patrols. Workers keep mining in *Eye for an Eye*, and burrowed Lurkers ambush enemies in *True Colors*.
- **Gameplay and stability** — Improved pathfinding, transports, spell targeting and match scoring. Fixed a crash when a worker carrying a mission item died to an area effect.
- **Graphics and audio** — Improved cloaking, burrow effects, Remastered lighting, sound loops and fades.

[Changes since 1.9.40](docs/CHANGES-1.9.77.md)

## Included from 1.9.40

- Mind Control inherits the previous owner’s research. Feedback appears on its target, and refreshing Defensive Matrix clears the barrier correctly when it ends.
- The original campaign orders are restored for Dark Templars in *Eye for an Eye*, defenders in *Countdown*, and the simulated nuclear launch in *Emperor’s Fall (Ground Zero)*. Custom scenarios share these fixes.
- Battlefield audio follows the camera in stereo. Nuclear launches have a text warning and the listener’s advisor. Disabled units, damaged Terran buildings and repeatedly selected critters use their original sounds or effects.

[All changes in 1.9.40](docs/CHANGES-1.9.40.md)

## Included from 1.9.39

- Numbered control groups skip units disabled by Lockdown, Stasis or Maelstrom. Adding units respects the original selection rules for mines, eggs, critters and mission items.
- Hallucinations, summoning Archons and groups led by Aldaris show the original commands. Burrowed Zerg, deployed Siege Tanks and Ghosts directing a nuclear strike also get the correct buttons.
- Workers and transports use the original Return Cargo and Load slots. The Probe’s build menus use the original building positions.

[All changes in 1.9.39](docs/CHANGES-1.9.39.md)

## Included from 1.9.38

- **Gamepad controls** now shows **Hold to expand selection** and **D-pad unit selection** directly. Use **Button assignments** to bind **Command wheel** or **Center cursor lock**.
- When campaign dialogue finishes during a pause, resuming clears its portrait and caption. If the speaker is still talking, the portrait and caption stay with the line. In missions such as *Countdown*, unit voices also return on resume when that line was the reason they were muted.

[All changes in 1.9.38](docs/CHANGES-1.9.38.md)

## Included from 1.9.37

Unit voices now follow the language of the imported recordings. This fixes a case where Marines spoke German with English selected even though the English clips were installed. If a language is missing recordings, **App Options → Campaign and voices** identifies the missing unit voices. [1.9.37 changes](docs/CHANGES-1.9.37.md)

## Included from 1.9.36

- **Hard campaign AI** is an optional setting under **Game Options → Miscellaneous** during StarCraft and Brood War campaign missions. Enemy bases can send spare combat units on extra attacks and respond sooner to nearby threats. It defaults to off.
- **Skirmish AI** uses Spider Mines, repositions Siege Tanks and Lurkers under pressure, and adjusts the Zerg air force to enemies it can see. Zerg can mass Devourers against a fleet, bring more Guardians against ground forces and wait for reinforcements before launching a small wave.
- **Selection and commands** follow the original PC rules for mixed groups, hero portraits, crowded drag selections and building buttons. This includes when a Science Facility can research during add-on construction.
- **Classic graphics** fix the idle Nexus lights and the gray patch around the doodad in *Countdown*. Custom-match saves load when their cache directory needs to be recreated.
- **Controls and settings** add four gamepad options, keep your place in App Options and move FPS and order/rally lines into in-game Video Options. Remastered artwork and skins now have their own section.

[All changes in 1.9.36](docs/CHANGES-1.9.36.md)

## Included from 1.9.33

Select Larva stays available during Hatchery and Lair upgrades. Installed content lists console skins, building skins and animated water, with re-import guidance for older Remastered imports. [1.9.33 changes](docs/CHANGES-1.9.33.md)

## Included from 1.9.27

**Fury of the Swarm** now plays through correctly. The enemy Zerg retake lost outposts, Duran announces the new objective, and killing all 30 UED scientists wins the mission. If an older save is already stuck, restart this mission with your existing game data.

### Other changes between 1.9.13 and 1.9.27

- **PC multiplayer over Wi-Fi LAN.** Join a human-only StarCraft: Remastered game hosted on PC in Melee, Free For All or Top vs Bottom. The lobby can transfer a missing map when the host enables sharing. In-game chat and shared pause work across devices. [PC LAN setup](docs/remastered-pc-lan.md)
- **StarDroid multiplayer.** Find nearby games over Bluetooth or join a room on the same Wi-Fi LAN. StarDroid hosts can offer up to eight player slots and four observer slots.
- **Startup and updates.** The imported title art and music play while the menu loads. Repeat launches reuse campaign voice checks. Find new releases under **App Options → Check for updates**.
- **Remastered imports.** The folder picker recognizes installations with hidden build metadata. Selecting an SD card puts new graphics and temporary import files on the card.
- **Skirmish and controls.** Normal opponents regroup between attack waves, and Terran mixed waves use fewer Firebats. Flying buildings follow the latest landing order and draw in the correct order when they overlap. Simultaneous upgrades play one announcement.
- **Graphics and replays.** Remastered GPU graphics have optional bloom with enhanced lighting. Replays show actions per minute, and imported Classic UMS replays run shared-force triggers for each active player.

## Features

- StarCraft and Brood War campaigns, briefings, cinematics, saves and replays.
- Classic, Remastered and Carbot artwork for supported battlefield and interface graphics.
- CPU/GPU rendering options, zoom, widescreen menus, enlarged group icons and an optional FPS overlay.
- Custom games with computer opponents, optional Hero Mode and local non-UMS observers.
- Android multiplayer over Bluetooth, Wi-Fi Direct, and Wi-Fi LAN. [PC LAN setup](docs/remastered-pc-lan.md) explains how to join a supported StarCraft: Remastered PC match.
- **UMS support and common EUD support.** EUD compatibility is partial; not every map or Windows-specific extension works.
- Touch, mouse, keyboard and gamepad controls, with guides in the Controls menu.
- Nine built-in interface languages, additional text and voices from installed language packs, map filtering, and ZIP/RAR imports.

## Included from 1.9.13

- SCVs repair the rescued battlecruiser on Norad II and stop silently when minerals or gas run out.
- Text and speech can be selected independently across all 13 supported game locales.
- Fixed larva spawning at the unit limit, siege and cloak commands issued to dying units, and Lurker force fire.

For StarDroid multiplayer, update all Android players to the latest release.

## Included from 1.9.12

- Race-specific announcements, skirmish AI improvements and clearer Nearby connection diagnostics. [Full changes](docs/CHANGES-1.9.12.md)

## Included from 1.9.11

- Fixed protected EUD maps such as Poker Defense being rejected in Nearby Multiplayer with “Mission archive has invalid bounds”.
- Keeps the original map unchanged; editing or repacking the map is not needed.

## Included from 1.9.10

- Developer source downloads now receive a clear explanation when selected as game data.
- Test files from the developer source are rejected before they can replace working imported data.
- The patch diagnostic identifies known developer test data already imported and explains how to replace it.
- Clearer guidance explains which StarCraft files to import and what the patch diagnostic means.

## Included from 1.9.9

- Hardened Classic fallback selection against file-order conflicts during Remastered imports.
- Installation folder now detects Classic MPQ collections and complete Remastered installations inside the selected folder.

## Included from 1.9.8

- Fixed flashing and displaced shadows during burrowing and unburrowing in Remastered graphics.

## Included from 1.9.7

- Restored visible burrow markers for Zerg units in Remastered.
- Fixed the skipped Dragoon death animation in Remastered.

## Included from 1.9.6

- Replaced the zoom toggle and View Zoom with side-by-side **Minimum zoom** and **Maximum zoom** percentages.
- Touch, mouse and controller zoom stay within your chosen limits. Set both percentages alike for a fixed zoom.

## Included from 1.9.5

- Fixed HD/GPU slowdown when viewing remembered buildings in fog after loading a save.
- Added **Player statistics** in App Options for results, game time, combat totals, gathered resources and campaign progress.

Install over the current app without uninstalling. Imports from 1.9 onward remain valid.

## Included from 1.9.4

- Select Larvae remains available while a Hatchery, Lair or Hive researches or upgrades.
- Spore Colony requirements no longer list the Creep Colony being morphed.

## Included from 1.9.3

**Large unit group icons** appears and takes effect only while Widescreen is enabled. Turning Widescreen off restores normal icons; the saved choice is remembered for next time.

## Included from 1.9.2

Build 181 keeps the selection and move/attack buttons at their original heights when moved into side margins. The Enhanced Lighting fix for Disruption Web is retained. Install over 1.9.2 without uninstalling; no reimport is needed.

- Corrected localized menu labels and Cyrillic game text.
- Keyboard entry supports standard Android input methods and overlays the game without shrinking its viewport.
- Added optional touch controls in unused side margins when enough space is available.
- Improved Remastered group wireframes and control-group replacement.
- Corrected Protoss warp-in, Disruption Web and Dark Swarm effects in Remastered.
- Localized campaign mission names. Campaign unlocking remains in App Options.

Install over the existing app without uninstalling. Data already imported since 1.9 remains valid; no reimport is required.

## Included from 1.9.1

- Fixed false “Not enough storage” errors when importing maps.
- Fixed worker build-menu Cancel for SCVs, Probes and Drones in Classic and Remastered.

Install over 1.9 without uninstalling. **Data already imported for 1.9 remains valid.** Saves, replays, profiles, campaign progress, maps and settings are kept.

See [1.9.1 release notes](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.1).

## Included from 1.9

- GPU rendering for Classic graphics and automatic Remastered rendering optimizations.
- Local observer mode for non-UMS skirmishes, an FPS counter, and replay/results improvements.
- Improved installation and ZIP/RAR imports, language handling and map browsing.
- More common EUD support, including tested Poker Defense command pages and hero purchases. Compatibility remains partial.
- Campaign, controls and interface fixes, including the Norad II defeat crash.

See [1.9 changes](docs/CHANGES-1.9.md). Weave is the only bundled map; import other maps separately.

## Graphics

Remastered support covers units, terrain, menus, briefings, portraits and campaign artwork. Carbot / StarCraft Cartooned is available when its assets are included in your imported data.

In **App Options**, Classic / Remastered choices appear only when Remastered graphics are installed. The Remastered / Carbot choice appears only when usable Carbot data is installed. The existing SD/HD switch uses your selected HD artwork, including in supported multiplayer matches.

## Install

1. Install **[StarDroid-1.9.77.apk](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.77/StarDroid-1.9.77.apk)**. To update, install over the existing app **without uninstalling**.
2. Import game data if prompted, through **App Options → Import game files**. Choose **Installation folder** or **Files or archives**. Existing game data carries over. If **Installed content** flags missing skins or animated water, re-import your Remastered installation to add them.
3. Import maps as `.scm`, `.scx`, ZIP or RAR files. Use the same app version on every multiplayer device.

**Use your installed StarCraft game files.** The StarDroid developer source ZIP and GitHub “Source code” downloads contain app code, not playable game data. Do not import them into the app.

**Classic files:** import `StarDat.mpq`, `BrooDat.mpq` and `Patch_rt.mpq`. Import `StarCraft.mpq` and `BroodWar.mpq` from the original installation media for campaigns and movies.

**Remastered / Carbot files:** import the installation folder, or a ZIP/RAR containing the **Data** folder and its matching **.build.info** file together. A complete installation can also supply Classic gameplay data, both campaigns, menus, portraits, music and the included movies. Use the normal game-data importer; separate original MPQs are not required for a fresh complete import.

A fresh Remastered import creates the compatible Classic `patch_rt.mpq` from the installation's effective game data. Existing imports made since 1.9 remain valid, including converted Classic content and graphics. Later imports retain the normal preservation rules. Import a separate legacy `patch_rt.mpq` to replace the patch explicitly.

**Adding Carbot graphics:** if the Carbot option is missing, re-import your complete installation data once. The option appears only when the imported data contains usable Carbot assets.

**Game data is not included.** This is an unofficial fan project, not affiliated with Blizzard Entertainment.

[Player guide](docs/PLAYER-GUIDE.md) · [1.9 changes](docs/CHANGES-1.9.md) · [Checksums](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.77/StarDroid-1.9.77-SHA256SUMS.txt) · [Report a bug](https://github.com/kinopiowarrior/StarDroid/issues/new/choose)

## Development

The [complete 1.9.77 developer source archive](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.77/StarDroid-1.9.77-source.zip) includes the Android source, engine patches, build instructions and regression tests used for this release.

## Credits

Put together by **ToadWarrior**, using [OpenBW](https://github.com/OpenBW/openbw) and community projects. See [third-party credits](THIRD_PARTY.md) and [contributing](CONTRIBUTING.md).

StarCraft and Brood War belong to Blizzard Entertainment. StarCraft Cartooned artwork is by Carbot Animations.
