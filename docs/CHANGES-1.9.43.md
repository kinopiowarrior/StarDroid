# StarDroid 1.9.43 · normal Android build 224

This private build addresses the 111 findings numbered 194–304 in the 1.9.42 follow-up audit, the outstanding Scourge casualty in #148, and the Classic Nexus glow. Numbers below refer to that audit.

## Combat and targeting

| ID | Change |
|---|---|
| 148, 194 | A Scourge's successful attack and a Spider Mine's detonation consume the unit without adding a combat casualty. |
| 195 | Detonation, loss of the Ghost and destruction of the Silo dispose of the Nuclear Missile without recording a missile casualty. |
| 196–197 | Carrier hangar cleanup and destruction of a paired Nydus exit no longer inflate losses. |
| 198–200 | Building an Extractor, discarding a launched Scarab and friendly crushing during landing or sieging no longer add false casualties. The enemy burrowed-unit control survived landing. |
| 201–202 | Eligible computer-controlled hallucinations receive a regional military assignment. A ground unit with an order on another island can request transport. |
| 203–205 | Eligible Ghosts, Wraiths and their variants can cloak when hit. Idle Carriers and Reavers return to army control. Interrupted AI orders return units to the idle behavior for their role. |
| 206–207 | A Vulture that stalls short of its mine site can leave the failed order. A guard stalled on the way to its post can adopt its actual position. |
| 208–211 | Computer-controlled Marines and Firebats use the stock unit, HP, Ensnare and current-order tests for Stim. This includes hero and Hold Position cases. |
| 212 | An AI Lurker moving under fire can burrow when the hit reaction calls for it. |
| 213 | Attack clicks in fog use currently visible targets or the remembered building information for that location. A newly built, unseen structure retains its hidden identity. |
| 214–215 | Right-clicking the sole selected unit avoids a spurious self-target. Attack and Move on the minimap use the clicked ground coordinates. |
| 216 | Floor traps check for a nearby eligible enemy before starting to hide. |
| 217–218 | Larvae losing creep and exhausted mineral fields use the stock removal path for map death counters. |

## Campaign and map scripts

| ID | Change |
|---|---|
| 219 | Installation doors and traps accept the stock mission toggle encoding. Checked the actual Jacobs Installation and Amerigo trigger records. |
| 220 | A limited Remove Unit At Location applies its allowance to each designated player. |
| 221–222 | Triggered Move and Attack update a guard's post. A unit moved by a teleport trigger retains its next queued order. |
| 223–226 | A failed teleport consumes its candidate slot. Grounded structures need to be finished and fit the destination build tiles. Moving an attached Factory separates its Machine Shop at the old site. |
| 227 | Trigger HP and shield percentages follow the original integer arithmetic, including oversized map-authored values. |
| 228–229 | Empty Display Text preserves the briefing caption and expiry. Adjacent briefing records receive distinct updates. |
| 230–231 | Invincibility actions include eligible hallucinations. Doodad-state actions can match a transport through the specified passenger and owner. |
| 232 | Creating units for multiple players uses the original interleaved allocation order. |
| 233–234 | Attack Do can continue after the attack manager accepts its request. Attack Clear releases the old regional attack. |
| 235–236 | Strategic Suicide keeps the town at its base. Start Campaign preserves the current difficulty. |
| 237–238 | Wait Secure and Wait for Upgrades use the manager's readiness state. Implode returns control correctly in a standalone script. |
| 239–240 | Region Size follows the connected-region check. Allies Watch tracks the actual resource-area number. |
| 241–242 | Random Suicide can retain an existing enemy target and dispatch eligible unarmed support units. |
| 243–245 | A new Area Town must claim an eligible depot. Capture Regions updates the frontier. Build Bunkers uses an eligible bunker location before consuming its regional request. |
| 246–248 | Suicide-wave workers leave town duties. Deployed Tanks can unsiege before moving to their target. A temporary transport disable preserves an assigned pickup. |
| 249 | A scripted nuclear strike can proceed while a missile is already in production. |
| 250 | Switching to Rescue Passive includes unfinished units and releases town assignments. |
| 251–252 | Rescuing an individual transfers that unit. Its former owner's technologies and a transport's passengers keep their existing ownership. |
| 253–254 | A base rescue includes detached add-ons and hallucinations. Paid research and training can finish under the new owner. |
| 255 | A disabling map action respects an uninterruptible animation and takes effect when permitted. |

## Sound and notifications

| ID | Change |
|---|---|
| 256 | Applying Plague waits for actual damage before notifying the player of an attack. |
| 257–260 | Repeated squad selections can reach annoyed voices. Selection and order input maintain the correct response history and debounce across mission speech mute and the Unit Responses setting. |
| 261–263 | Active unit voices keep their initial playback level. Construction completion and add-on placement use their stock notification behavior during a mission speech mute. |
| 264 | A rejected build or landing command can identify the unit and location that issued the error. |
| 265–267 | The outgoing music fades into the briefing. Menu hover sounds respect their interval, and clicking can play independently of an active hover sound. |
| 268–270 | Builders report a newly obstructed site or a resource shortfall found on arrival. Morphing Zerg buildings notify at the original completion stage. |
| 271–273 | New race music starts at the proper level during a long speech mute. Replay audio respects source visibility. Script-created reinforcements bypass the new-unit training announcement. |
| 274–276 | Results tally audio follows the column values and timing. Muted menu and tally sounds stay silent when volume returns. Tapping the active score tab preserves the tally. |

## Graphics and player feedback

| ID | Change |
|---|---|
| Classic Nexus | A completed, idle Nexus draws the stock animated blue crystal glow using the tileset palette. Probe production uses its separate animation state. |
| 277–278 | Overlapping aircraft are picked in drawing order. A selected target's ring alternates correctly during a target blink. |
| 279–280 | Remembered Terran structures preserve the working lights from the last visible state. A partially clipped health bar follows the original viewport-edge drawing rule. |
| 281–282 | The shield meter has its stepped left edge. Foreign casters and Broodlings keep the correct vertical health-bar position. |
| 283–285 | A replay selection suppresses the Pylon placement field. Battlefield energy meters respect local ownership. An enemy-only or Stasis-only selection gives no false move confirmation. |
| 286–288 | Eligible completed construction shows its builder or structure portrait. Finished research and upgrades update the minimap and last-event location. Training notifications respect a campaign transmission's focus. |
| 289–290 | A rescued beacon flashes and requests the listener's rescue cue. Disabled floor traps move to their proper drawing layer. |
| 291–293 | Enemy supply stays private. Both supply displays round half supply up and the provider panel shows the map's actual race cap. |
| 294–295 | Live enemy refineries keep their gas amount private. An exhausted geyser or owned refinery uses the localized Depleted label. |
| 296–297 | Casters can show earned kills. Scourge and Infested Terrans hide the kill line. Hallucination equipment and kill counts follow the viewer and replay rules. |
| 298–299 | Owned unarmed Protoss structures display their shield upgrade. Foreign armed buildings keep their equipment details private in live play. |
| 300–301 | Eligible Vultures and Raynor show their remaining Spider Mines. An idle Nuclear Silo shows its stocked missile count. |
| 302–304 | The resource strip displays races with available supply, counts mineral and gas changes toward the balance, and hides when a replay has no eligible selection. Selecting another replay owner switches to that player's balance. |

## Verification

| What was tested | Result |
|---|---|
| Combat and orders | 325 native checks with the original core archives and The Battle of Braxis. The 66 previous order checks also passed. |
| Mission triggers, rescue and briefings | 216 native assertions, 12 new briefing checks and 25 previous briefing checks passed. The test exercised the actual trap records from The Jacobs Installation and The Amerigo through the production trigger handler. |
| Campaign AI | All 18 script and AI findings passed focused tests. In the actual Desperate Alliance endgame comparison, the old rules moved the computer town to (0,0). Build 224 kept it at (1360,704). Tests also advanced simulation with a rescued passenger aboard a transport and loaded the new AI fields from a save. |
| Campaign coverage | Each of the 64 stock missions reached frame 600. The Trump Card and The Kel-Morian Combine also reached frame 1,600 from fresh starts. These are startup and short-simulation checks. |
| Sound and music | Stock sound selection, generated stereo samples, game event dispatch, pause and replay tests passed. The prior voice/EUD suite passed 251 checks. Original PC routines separately verified hover timing, score timing and the briefing fade. |
| Targeting and effects | 1,066 focused assertions exercised picking, orders, fog snapshots and meter rendering. Four shield-meter crops matched pixels from the original 1.16.1 x86 renderer. |
| Classic Nexus | All five stock glow frames on all eight tilesets passed CPU and offscreen OpenGL ES comparisons. All five Desert frames also matched the original x86 draw routine on the same surface. A completed, idle Nexus showed the glow in the engine. |
| Resource and unit panels | 235 native checks with original assets, including owner, opponent, replay and scenario cases. Twelve Java presentation cases checked the labels, counter timing, hit areas and stock indicators. The original PC resource-counter routine also matched the arithmetic for 126 gradual and instant balance changes. |
| Save and replay compatibility | An executable built from the 1.9.42 source generated a save and replay. Build 224 reproduced the previous simulation checksums at frames 300, 450 and 600, including a re-save and backward seek. A build 224 recording passed the same continuation checks. |

The PC comparisons above executed individual routines from the original Brood War 1.16.1 executable. The gameplay regression suites ran on the host with original game data. The signed universal APK installed on an Android 8 x86-64 software emulator, opened the original animated main menu and started a live Brood War melee game on Weave v1. The game rendered the Classic Protoss Nexus, minerals, geyser and HUD. The stock core archives were placed in app storage for this check. Physical Android hardware and complete campaign playthroughs remain untested.

The source archive includes the focused tests, checks by issue number and the earlier audit. The normal APK targets ARM64 and x86-64. The campaign media and PC executable are supplied separately by the tester.

Two older project checks still have baseline failures. With the same two start markers supplied to its legacy map fixture, the build 197 movement/script suite returned 44 passes and the same four failures on both 1.9.42 and 1.9.43. A separate legacy interface-snapshot check also reports differences on the unchanged 1.9.42 source. These results are excluded from the passing totals above.
