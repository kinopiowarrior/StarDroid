# StarDroid 1.9.40

Build 221 corrects eleven differences from PC Brood War 1.16.1 in combat, campaign scripts, sound and visual effects.

## Combat

- Mind Control transfers the previous owner's applicable researched abilities and upgrade levels. The new owner keeps any higher level they already have.
- Feedback puts its effect on the unit that lost energy, including its death flash when the damage kills it.
- Recasting Defensive Matrix refreshes the barrier. Its graphics clear when it expires or breaks, including duplicate layers left over in older saves.

## Campaign scripts

- In *Eye for an Eye*, the Dark Templar instruction sends the computer player's eligible Dark Templars to the scripted region. Other units keep their orders.
- In *Countdown*, the Harass Here instruction leaves the defenders' orders alone.
- In *Emperor’s Fall (Ground Zero)*, the simulated nuclear launch updates the computer player's nuclear timing. It leaves the Ghost and its missile available. A Ghost that loses its launch order or changes owners releases its claim on a stockpiled missile for the next computer-controlled Ghost.
- The related wander instruction affects the player’s units inside the scripted rectangle. Scripted Disruption Web and Recall require an eligible idle caster with enough energy. An explicit nuclear strike requires a ready missile and can still fire during the automatic-launch cooldown.
- These changes apply wherever a campaign or custom scenario uses the same instructions.

## Sound and effects

- A nuclear launch displays the seven-second warning and plays the advisor for the listener's race.
- Battlefield sounds pan left or right with their position relative to the camera. Interface sounds and global alerts stay centered.
- Selecting a unit held in Stasis, Lockdown or Maelstrom plays the interface click. Damaged Terran buildings use the appropriate fire sound when selected.
- Repeatedly selecting a neutral critter in single-player can trigger its original explosion. The effect removes the critter and leaves nearby units unharmed.

Existing saves remain readable. Players in a StarDroid multiplayer room should use the same version. The signed Android APK and full developer source are available on the [1.9.40 release page](https://github.com/kinopiowarrior/StarDroid/releases/tag/v1.9.40).
