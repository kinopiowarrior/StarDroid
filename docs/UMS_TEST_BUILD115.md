# test115 implementation notes

Continues the exact delivered test114 source. Addresses three reported symptoms: Terran armies idling at home, older attack waves stopping outside enemy bases, and enemy-looking sprites moving through fog.

## Native skirmish AI

Terran supplemental production could create late units, including Battlecruisers, that the imported script's next wave did not request. Terran now uses the periodic surplus dispatch already used by the other native skirmish races. Home defenders, bunker troops and transport reservations remain protected.

Attack reservations now account for all of an owner's towns. Units cannot be recruited twice by separate towns. Surviving attackers recover from destinations whose enemy has disappeared, inaccessible targets when a reachable alternative exists, and advance orders stopped short of an occupied objective. Healthy movement, active combat, spells, queued orders and transports are preserved. Idle Medics, Carriers and Reavers remain eligible for reinforcements, while active healing and escort assignments keep their targets. Per-unit targets account for weapon eligibility and reachability; transport destinations follow the same objective choice.

These changes apply to the native Easy, Normal and Hard skirmish policies. Campaign, UMS and Original CPU policies retain their authored AI behavior. The implementation adds no serialized simulation fields.

## Fog rendering

The unit renderer already hid living enemy units outside current vision. Detached sprites such as High Templar afterimages, projectiles and dying effects could bypass that check and draw anywhere the terrain had been explored. The renderer now applies the native sprite visibility mask to those effects.

Living unit detection, cloaking, last-seen building snapshots, terrain doodads, shared vision, observer views and intentional map reveal keep their existing behavior. The added sprite ownership mask is temporary presentation state and does not change vision, targeting, simulation hashes or saves.

## Save, replay and multiplayer compatibility

Android version name remains 1.1.1, version code 115. Save schema remains 22. Genuine saves made by test114 are checked under the new runtime; they retain their recorded state and options, then use the corrected AI.

Replay engine 115, Nearby build 115 and Room protocol 83 prevent different AI simulations from mixing. Earlier StarDroid replays require their original build and are rejected by test115 rather than playing with divergent AI. All multiplayer participants must update.

## Validation

The exact release gates are in `tests/release_plan115.json`. Tests include focused failure reproduction, long 2v2/3v3 team simulations, original High Templar iscript and framebuffer comparisons, genuine test114 saves, old-version rejection and retained all-race CPU policy and UMS save/replay/lockstep scenarios.

Long scenarios use generated connected terrain and real native economy/production/combat. They are not the reporter's exact unavailable map or replay. Renderer checks use original game data on the native host renderer. No physical Android or live two-phone radio test is claimed. Historical test records remain unchanged; the existing community map collection is not newly playthrough-tested.
