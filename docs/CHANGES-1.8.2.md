# StarDroid 1.8.2

Correct building-selection portraits throughout the Brood War campaigns, and import Classic game content directly from a Remastered installation.

- Zerg buildings that use the Overmind advisor portrait now use the blue Cerebrate (Daggoth).
- Protoss buildings that use the standard advisor portrait now use Fenix in his Dragoon.
- Covers every built-in Brood War mission, including alternate mission branches and Dark Origin, in Classic, Remastered and Carbot graphics.

This follows the original game's campaign portrait rule. It also applies to enemy buildings in the Terran campaign; the original routine has no Overmind-faction exception. Named characters and buildings with their own distinct portraits keep them. Briefings, transmissions and unit-ready announcements are unchanged.

Original StarCraft missions, custom games, UMS/EUD maps and multiplayer retain their existing portrait behavior.

The normal game-data importer now recognizes a complete StarCraft installation containing `Data` and its matching `.build.info`. It can install Classic gameplay data, StarCraft and Brood War campaigns, menus, fonts, portraits, music, and the included intro/campaign movies. ZIP and RAR installation archives are supported. Existing working Classic data is preserved.

Install over your existing app without uninstalling. The portrait fix needs no re-import. Re-import the complete Remastered installation to add its movie files if you imported it with an earlier build. Saves and the 1.8 multiplayer/replay formats remain compatible.

The matching source ZIP includes the mission audit and regression tests. Physical Android rendering and movie playback were not tested for this update.

Technical evidence and mission coverage: [Campaign building portraits](CAMPAIGN-PORTRAITS-1.8.2.md).
