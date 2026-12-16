# StarDroid 1.9 release history

[Current version](../README.md) · [1.9.79 scenery](CHANGES-1.9.79.md) · [1.9.78 debris](CHANGES-1.9.78.md) · [1.9.77 improvements](CHANGES-1.9.77.md) · [All GitHub releases](https://github.com/kinopiowarrior/StarDroid/releases)

## 1.9.40

- Mind Control inherits the previous owner’s research. Feedback appears on its target, and refreshing Defensive Matrix clears the barrier correctly when it ends.
- The original campaign orders are restored for Dark Templars in *Eye for an Eye*, defenders in *Countdown*, and the simulated nuclear launch in *Emperor’s Fall (Ground Zero)*. Custom scenarios share these fixes.
- Battlefield audio follows the camera in stereo. Nuclear launches have a text warning and the listener’s advisor. Disabled units, damaged Terran buildings and repeatedly selected critters use their original sounds or effects.

[All changes in 1.9.40](CHANGES-1.9.40.md)

## 1.9.39

- Numbered control groups skip units disabled by Lockdown, Stasis or Maelstrom. Adding units respects the original selection rules for mines, eggs, critters and mission items.
- Hallucinations, summoning Archons and groups led by Aldaris show the original commands. Burrowed Zerg, deployed Siege Tanks and Ghosts directing a nuclear strike also get the correct buttons.
- Workers and transports use the original Return Cargo and Load slots. The Probe’s build menus use the original building positions.

[All changes in 1.9.39](CHANGES-1.9.39.md)

## 1.9.38

- **Gamepad controls** now shows **Hold to expand selection** and **D-pad unit selection** directly. Use **Button assignments** to bind **Command wheel** or **Center cursor lock**.
- When campaign dialogue finishes during a pause, resuming clears its portrait and caption. If the speaker is still talking, the portrait and caption stay with the line. In missions such as *Countdown*, unit voices also return on resume when that line was the reason they were muted.

[All changes in 1.9.38](CHANGES-1.9.38.md)

## 1.9.37

Unit voices now follow the language of the imported recordings. This fixes a case where Marines spoke German with English selected even though the English clips were installed. If a language is missing recordings, **App Options → Campaign and voices** identifies the missing unit voices. [1.9.37 changes](CHANGES-1.9.37.md)

## 1.9.36

- **Hard campaign AI** is an optional setting under **Game Options → Miscellaneous** during StarCraft and Brood War campaign missions. Enemy bases can send spare combat units on extra attacks and respond sooner to nearby threats. It defaults to off.
- **Skirmish AI** uses Spider Mines, repositions Siege Tanks and Lurkers under pressure, and adjusts the Zerg air force to enemies it can see. Zerg can mass Devourers against a fleet, bring more Guardians against ground forces and wait for reinforcements before launching a small wave.
- **Selection and commands** follow the original PC rules for mixed groups, hero portraits, crowded drag selections and building buttons. This includes when a Science Facility can research during add-on construction.
- **Classic graphics** fix the idle Nexus lights and the gray patch around the doodad in *Countdown*. Custom-match saves load when their cache directory needs to be recreated.
- **Controls and settings** add four gamepad options, keep your place in App Options and move FPS and order/rally lines into in-game Video Options. Remastered artwork and skins now have their own section.

[All changes in 1.9.36](CHANGES-1.9.36.md)

## 1.9.33

Select Larva stays available during Hatchery and Lair upgrades. Installed content lists console skins, building skins and animated water, with re-import guidance for older Remastered imports. [1.9.33 changes](CHANGES-1.9.33.md)

## 1.9.27

**Fury of the Swarm** now plays through correctly. The enemy Zerg retake lost outposts, Duran announces the new objective, and killing all 30 UED scientists wins the mission. If an older save is already stuck, restart this mission with your existing game data.

### Other changes between 1.9.13 and 1.9.27

- **PC multiplayer over Wi-Fi LAN.** Join a human-only StarCraft: Remastered game hosted on PC in Melee, Free For All or Top vs Bottom. The lobby can transfer a missing map when the host enables sharing. In-game chat and shared pause work across devices. [PC LAN setup](remastered-pc-lan.md)
- **StarDroid multiplayer.** Find nearby games over Bluetooth or join a room on the same Wi-Fi LAN. StarDroid hosts can offer up to eight player slots and four observer slots.
- **Startup and updates.** The imported title art and music play while the menu loads. Repeat launches reuse campaign voice checks. Find new releases under **App Options → Check for updates**.
- **Remastered imports.** The folder picker recognizes installations with hidden build metadata. Selecting an SD card puts new graphics and temporary import files on the card.
- **Skirmish and controls.** Normal opponents regroup between attack waves, and Terran mixed waves use fewer Firebats. Flying buildings follow the latest landing order and draw in the correct order when they overlap. Simultaneous upgrades play one announcement.
- **Graphics and replays.** Remastered GPU graphics have optional bloom with enhanced lighting. Replays show actions per minute, and imported Classic UMS replays run shared-force triggers for each active player.

## 1.9.13

- SCVs repair the rescued battlecruiser on Norad II and stop silently when minerals or gas run out.
- Text and speech can be selected independently across all 13 supported game locales.
- Fixed larva spawning at the unit limit, siege and cloak commands issued to dying units, and Lurker force fire.

For StarDroid multiplayer, update all Android players to the latest release.

## 1.9.12

- Race-specific announcements, skirmish AI improvements and clearer Nearby connection diagnostics. [Full changes](CHANGES-1.9.12.md)

## 1.9.11

- Fixed protected EUD maps such as Poker Defense being rejected in Nearby Multiplayer with “Mission archive has invalid bounds”.
- Keeps the original map unchanged; editing or repacking the map is not needed.

## 1.9.10

- Developer source downloads now receive a clear explanation when selected as game data.
- Test files from the developer source are rejected before they can replace working imported data.
- The patch diagnostic identifies known developer test data already imported and explains how to replace it.
- Clearer guidance explains which StarCraft files to import and what the patch diagnostic means.

## 1.9.9

- Hardened Classic fallback selection against file-order conflicts during Remastered imports.
- Installation folder now detects Classic MPQ collections and complete Remastered installations inside the selected folder.

## 1.9.8

- Fixed flashing and displaced shadows during burrowing and unburrowing in Remastered graphics.

## 1.9.7

- Restored visible burrow markers for Zerg units in Remastered.
- Fixed the skipped Dragoon death animation in Remastered.

## 1.9.6

- Replaced the zoom toggle and View Zoom with side-by-side **Minimum zoom** and **Maximum zoom** percentages.
- Touch, mouse and controller zoom stay within your chosen limits. Set both percentages alike for a fixed zoom.

## 1.9.5

- Fixed HD/GPU slowdown when viewing remembered buildings in fog after loading a save.
- Added **Player statistics** in App Options for results, game time, combat totals, gathered resources and campaign progress.

Install over the current app without uninstalling. Imports from 1.9 onward remain valid.

## 1.9.4

- Select Larvae remains available while a Hatchery, Lair or Hive researches or upgrades.
- Spore Colony requirements no longer list the Creep Colony being morphed.

## 1.9.3

**Large unit group icons** appears and takes effect only while Widescreen is enabled. Turning Widescreen off restores normal icons; the saved choice is remembered for next time.

## 1.9.2

Build 181 keeps the selection and move/attack buttons at their original heights when moved into side margins. The Enhanced Lighting fix for Disruption Web is retained. Install over 1.9.2 without uninstalling; no reimport is needed.

- Corrected localized menu labels and Cyrillic game text.
- Keyboard entry supports standard Android input methods and overlays the game without shrinking its viewport.
- Added optional touch controls in unused side margins when enough space is available.
- Improved Remastered group wireframes and control-group replacement.
- Corrected Protoss warp-in, Disruption Web and Dark Swarm effects in Remastered.
- Localized campaign mission names. Campaign unlocking remains in App Options.

Install over the existing app without uninstalling. Data already imported since 1.9 remains valid; no reimport is required.

## 1.9.1

- Fixed false “Not enough storage” errors when importing maps.
- Fixed worker build-menu Cancel for SCVs, Probes and Drones in Classic and Remastered.

Install over 1.9 without uninstalling. **Data already imported for 1.9 remains valid.** Saves, replays, profiles, campaign progress, maps and settings are kept.

See [1.9.1 release notes](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.1).

## 1.9

- GPU rendering for Classic graphics and automatic Remastered rendering optimizations.
- Local observer mode for non-UMS skirmishes, an FPS counter, and replay/results improvements.
- Improved installation and ZIP/RAR imports, language handling and map browsing.
- More common EUD support, including tested Poker Defense command pages and hero purchases. Compatibility remains partial.
- Campaign, controls and interface fixes, including the Norad II defeat crash.

See [1.9 changes](CHANGES-1.9.md). Weave is the only bundled map; import other maps separately.
