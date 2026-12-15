# StarDroid 1.9.1

Regular StarDroid, Android version code 176. Based on the published 1.9 source and APK.

- Fixed the false “Not enough storage to import maps” message when the private archive work folder had not yet been created. Map import now lets the archive importer create and check its staging folder in the correct order. Actual free-space and size limits remain enforced.
- Fixed the Cancel button returning from worker construction menus. The generated local Cancel button is routed to the existing Escape handler instead of being rejected as an incomplete native command. The shared fix applies to Terran SCVs, Protoss Probes and Zerg Drones in Classic and Remastered graphics.

Install over the regular 1.9 app. The application ID and signing certificate are unchanged. This patch does not introduce another game-data reimport requirement: data already refreshed for 1.9 remains current. Saves, replays, maps and settings keep their existing formats. Native engine and multiplayer protocol remain 174; save schema remains 28.

