# StarDroid 1.8.9

- Add **Import** and **Export** under **App Options → Player backup** for Player IDs, campaign progress and all six save slots. Import replaces the current profiles and saves after confirmation. Keep the ZIP outside the app before uninstalling.
- Reduce enhanced-lighting uploads and repeated calculations; improve sprite-cache eviction and audio mixing. General graphics cache limits stay unchanged.
- Fix Classic portrait flicker while switching animation clips.
- Place the lower selection/cursor button exactly one button height below its normal position on the same edge.
- Restore multiplayer diplomacy beside the minimap terrain toggle: alliances, shared vision and allied victory, with team/FFA restrictions. **Alt+A** opens it too.
- Fix rapid cloak/decloak checks for Ghosts, Wraiths and their heroes, including Duran and Kerrigan; correct shared ability validation for mixed selections.
- Use the adjutant landing-zone warning for blocked Terran add-ons and landings. Protect unit-ready speech under sound load and prevent rescued-unit announcements from stacking or queuing an entire group.
- Use imported localized campaign introduction screens and improve partial-language interface fallback.

**Charon Boosters still requires an Armory.** That is the original Brood War requirement.

Install over the existing app to retain data. Multiplayer players must use this version. Simulation/replay, Nearby and Room compatibility are now 151; save schema remains 22.

Host regression tests passed. Lighting and mixer measurements use synthetic host workloads, not phone FPS. Physical Android, original mission playthroughs and live wireless multiplayer were not tested for this update.
