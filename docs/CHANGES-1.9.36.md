# StarDroid 1.9.36

Build 217 runs on Android 8.0 and later on ARM64 and x86-64. These notes cover every update since the previous public release, 1.9.33.

## Campaign and skirmish AI

- Added **Hard campaign AI** under **Game Options → Miscellaneous** during official StarCraft and Brood War missions. It starts off. With it enabled, established enemy bases can send extra raids using spare fighters. With **Nearby enemies defend their base** enabled, those bases can also intercept visible threats sooner. Mission scripts keep their reserved troops, heroes and objectives. Campaign saves remember the difficulty.
- In skirmishes with the improved computer opponents, Siege Tanks can pull back when ground attackers rush inside siege range. Terran opponents research Spider Mines at the Machine Shop. Vultures place mines against eligible ground targets, leave space between mines, and can resume their previous orders afterward.
- Zerg adjust Devourer and Scourge production to the enemy air force they can see. Greater Spires can support several Guardians against ground forces. Under pressure from detected, shorter-ranged ground attackers, Lurkers can fire, unburrow, reposition and burrow again.
- Zerg can assemble more combat units before launching a late attack. They can still commit their remaining fighters if they can no longer reinforce. The Original skirmish AI remains available.

## Selection and command buttons

- Mixed groups now use Brood War's individual unit ranks for the speaking portrait and its separate rules for the group's command card. Ties keep the earlier unit. For example, Zeratul outranks a Dark Templar and ties a Battlecruiser. Workers, cloaking units and ground Zerg use their appropriate shared commands.
- Dragging across more than 12 units uses the original selection limit and replacement order. Double-tapping considers unit type and cloaked, burrowed or hallucinated state. Lockdown, Stasis and Maelstrom remove the affected member from a group while a lone disabled unit stays inspectable.
- Corrected building commands during add-on placement and construction, production and research, including enabled states, icons, positions and English shortcuts. A Factory constructing a Machine Shop keeps Rally and Cancel. A Science Facility constructing an add-on shows Cancel, and a second idle Science Facility can still research.
- Other fixes cover Bunker Load, Nuclear Silo commands, tower orders, Fleet Beacon research, Hydralisk Den Lurker Aspect, the Infested Command Center's rally button, full production queues and Nydus Canal exits. The building tests cover all 51 playable structures across all three races.

## Graphics, controls and saves

- The idle Classic Nexus displays its original unlit appearance and still lights up when training a Probe.
- Fixed fog darkening visible ground around the Twilight doodad in the Brood War mission *Countdown*. This preserves the game's underlying line of sight.
- **Game Options → Controls → Gamepad controls → Selection and commands** adds hold-to-expand box selection, D-pad group-member selection and a command wheel around the cursor. You can also bind a button to toggle the cursor's center lock.
- **Show FPS** and **Show order & rally lines** are under in-game **Game Options → Video Options**. Both default to off. App Options keeps its scroll position after a change, and Remastered artwork and skins have their own section. Removed the warning for dropping below 60 APM.
- Fixed a missing-directory error when loading custom-match saves. The loader recreates the required cache directory. [Issue #23](https://github.com/kinopiowarrior/StarDroid/issues/23)

Install the APK over the existing app to keep imported data and saves. Use 1.9.36 on every device in a StarDroid multiplayer session. The matching source ZIP and SHA-256 checksums are available on the [release page](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.36).
