# StarDroid 1.9.43 parity audit

**60 additional differences in normal build 224, numbered #305–364.** The reference is the original StarCraft: Brood War 1.16.1 PC executable and retail game data. This was a read-only audit.

| Area | Findings | IDs |
|---|---:|---|
| Combat and targeting | 12 | #305–316 |
| Missions and computer opponents | 14 | #317–330 |
| Briefings and results | 7 | #331–337 |
| Sound and notifications | 10 | #338–347 |
| Battlefield and HUD | 17 | #348–364 |

## Where to see the differences

- **Worker control, #312 and #313.** Select Gather and click an enemy Marine. An SCV, Drone or Probe attacks it in StarDroid. An SCV given Repair on empty ground can instead stand still where PC would move it.
- **Spell targeting, #314.** Storm or Plague can lose a moving target between the click and cast. The test captured the command and the casting coordinates.
- **Campaign script, #317.** Moving a morphing Zerg egg or cocoon can leave it stuck. All three unmoved controls finished in the same 670-frame test.
- **Stock campaign audio, #337.** The “Right.” line in The Big Push left the speaker’s portrait moving 280 ms longer in StarDroid.
- **High-refresh sound, #344.** At 60 Hz a second area can warn again after about 1.67 seconds. PC waits ten seconds.
- **Unit information, #348 and #351.** An undamaged Creep Colony starting a Sunken morph shows 400/300 HP. A parasitized passenger can lose its marked frame when loaded into an unaffected Dropship.

## How the comparison was made

The tests ran StarDroid’s production native engine, indexed renderer, audio mixer or Java UI code as appropriate. The original 1.16.1 x86 routines were executed in isolation with matching inputs. Some cases also used the original call sites, strings and graphics to establish which feedback the game requests. Timers, audio devices and target selection were controlled where the comparison required them. Pixel counts refer to the indexed game image before phone scaling.

The campaign scan covered 64 shipped entries, including the tutorial and branches. It identified which authored actions the maps actually use. Particular arrangements of units and attacks were tested separately. The Big Push and Patriot’s Blood entries below identify exactly which original mission records were exercised. Custom-only AI instructions and briefing cases are labeled.

This pass did not include a full Windows-client playthrough or a new Android-device run. The results establish the behaviors below under the stated conditions. Other missions, combinations and timing sequences may reveal more.

## Combat and targeting

**#305. A missed shot can make an unassigned computer hero cloak.** One missed Gauss shot did zero damage to Tom Kazansky and Sarah Kerrigan. Each spent 25 energy to cloak in StarDroid. Jim Raynor and Gantrithor also retargeted without a unit AI assignment. The original calls the damage reaction on a miss only when the victim has an AI assignment. Assigned Wraiths and Ghosts were the control.

Comparison — PC 0x48B7E0–0x48B7FD.

**#306. An Interceptor can draw a base’s response away from its Carrier.** An Interceptor hit a mobile SCV for five damage. StarDroid recorded the Interceptor as the threat. The original passed the Carrier to its AI response. A stationary victim outside the Carrier’s reach kept the Interceptor as its threat on PC.

Comparison — PC 0x43F320, 0x43AD60, 0x43F559.

**#307. A guard can keep pursuing a distant enemy instead of returning to its post.** A computer Marine was 492 pixels from its assigned post, outside the post’s region, and its enemy was 571 pixels away. StarDroid continued the chase. The original issued Computer Return to the post. It kept the attack for controls inside the home region, within the return threshold, already in weapon range, targeting a building, or lacking a guard assignment.

Comparison — PC 0x479BD0 and 0x462EA0.

**#308. Patrol drops a visible unit as its target.** Choose Patrol and click a visible Marine. The original flashed the unit for 31 ticks and sent Patrol with its unit ID. StarDroid marked the ground and sent Patrol without the ID. Both sent an untargeted Patrol on empty ground.

Comparison — PC 0x4BD500 and 0x4C0300. Native issue_target.

**#309. Attack on a remembered building sends the wrong order.** Attack-click an enemy Bunker’s last-seen image in fog. PC sent Move to Attack (9). StarDroid sent Attack Move (14). This case starts with a previously observed building, distinct from the never-seen building in #213.

Comparison — PC 0x424380 and 0x46F5B0. Native issue_target.

**#310. Lockdown accepts an infantry target at the cursor.** At 150 energy, a Ghost targeting an enemy Marine got “Must target mechanical units” on PC, with no acknowledgment or order. StarDroid acknowledged the click and sent Lockdown to the Marine. Both accepted an enemy Vulture. This finding concerns order entry. It does not establish that a Marine becomes locked down.

Comparison — PC 0x46F5B0 and 0x4C0300. Native issue_target.

**#311. Lockdown accepts a click even after the Ghost loses the required energy.** Open Lockdown targeting at 150 energy, drop to 25, then click a valid Vulture. PC reported “Not enough energy” and sent no order. StarDroid acknowledged and sent Lockdown. At 150 remaining, both accepted it. Earlier #18 concerns energy lost after an order is already queued.

Comparison — PC 0x46F5B0. Native spell targeting.

**#312. Gather can make a worker attack an enemy.** Choose Gather and click an enemy Marine. All three StarDroid workers (SCV, Probe and Drone) entered Attack Unit with the Marine as their target. PC rejected the command for all three and told the player to target a resource. The SCV’s mineral-field and empty-ground controls behaved normally.

Comparison — PC 0x423B70 and 0x46F5B0. Native issue_target and command decoder.

**#313. Repair on empty ground can leave the SCV standing still.** On PC, clicking empty terrain with Repair active sent Move. StarDroid sent Repair with no target, and the SCV returned to idle. PC accepted a damaged mechanical target as the repair control. A Marine target also received a Repair order in StarDroid. PC rejected the Marine at the cursor.

Comparison — PC 0x423BD0 and 0x46F5B0. Native issue_target and order_Repair.

**#314. Psionic Storm and Plague lose the unit you clicked.** Both StarDroid spell cursors flashed the Marine but sent its old coordinates without its unit ID. PC sent the Marine’s ID. In a separate PC cast-phase test, its aim followed the Marine from (680,650) to (730,700). Both engines accepted fixed coordinates on empty ground. The tests establish what the caster targets before impact.

Comparison — PC 0x4BD500, 0x4C0300 and 0x492850. Native issue_target and order_Spell.

**#315. The computer checks whether to cancel construction at the wrong moment.** An unfinished 1,000-HP Barracks at 251 HP took five damage. StarDroid canceled it as it fell to 246. PC checked before damage and kept building. At 249 HP a miss, a hallucinated hit or a new Plague cast caused the PC to issue cancellation without damage, while StarDroid kept building. The exact 250-HP control elicited no PC cancellation for those zero-damage cases.

Comparison — PC 0x4797DF, 0x479637 and 0x43F3C3–0x43F3DB. Native combat hit and AI cancellation. Additional cases of the construction response previously tracked under #32.

**#316. Allied fire misses the computer’s construction-cancel response.** An allied non-worker force-fired on a different computer player’s unfinished Barracks at 249/1,000 HP. The original issued cancellation. StarDroid let the Barracks continue at 244 HP. The PC excluded same-owner fire and worker attackers from this response.

Comparison — PC 0x43F3C3–0x43F3DB. Native building attack reaction.

## Missions and computer opponents

**#317. Move Unit can leave a Zerg morph stuck.** A map trigger moved a Drone egg, Lurker egg or Guardian cocoon. StarDroid moved it and replaced its morph order. The timers froze at 300, 600 and 600. After 670 simulation frames all three were still stuck. All three unmoved controls finished. The original moved unfinished units without advancing their orders. Its completed-unit control did advance. Across 64 campaign titles there were 56 Move Unit actions in 16 titles, but none explicitly named one of these egg types. This freeze was reproduced in a controlled map scenario.

Comparison — PC 0x4C7CF0. Native Move Unit trigger and ZergUnitMorph.

**#318. A dying Marine loses its last opportunity to rescue a unit.** With a human Marine 35 pixels away on the first update of its death order, the original transferred the nearby rescuable unit. StarDroid found the Marine in the same area but left the unit unclaimed. Both transferred ownership with a living Marine.

Comparison — PC 0x4A1EF0 and 0x42FF80.

**#319. Suicide attacks leave an old attack region reserved.** Both stock suicide instructions left the previous target, region state and staging time intact in StarDroid. The original cleared the target and returned the staging region to idle. The relevant scripts appear in Desperate Alliance and The Dunes of Shakuras. The reservation was tested independently of a full mission.

Comparison — PC 0x45C06F and 0x439500. Native campaign_ai.h, Suicide.

**#320. Random Suicide restarts a Marine’s close-range fight.** A Marine already attacking a visible enemy Marine 64 pixels away received another attack order and reset to order state zero. PC left the existing fight alone. An idle Marine was dispatched in both. Moving its opponent to 448 pixels also allowed the PC to dispatch it again.

Comparison — PC 0x43E050 and 0x476930. Stock SuiR.

**#321. A stock Rush test can reverse the result when only an enemy Marine remains.** With just the enemy Marine, the original took the script branch and preserved the pending wave. StarDroid cleared the wave and ran the following 2,000-mineral grant. Empty-enemy, Supply Depot and Barracks controls agreed. Stock Zerg custom-level AI uses this Rush test.

Comparison — PC 0x45C309 and 0x43B0B0. Native ai_rush112.

**#322. Wait Finish Attack can release a script too early or block it too long.** A custom script waited for combat, then granted 2,000 minerals. PC waited in region states 1, 2, 8 and 9. StarDroid followed the global attack phase for all ten tested states. It paid early during a state-1 fight and withheld the grant for a state-7 region with an old phase still set.

Comparison — PC 0x45B9F1 and 0x436C90. Custom AI instruction 99.

**#323. Quick Attack leaves an already staged attack on its old schedule.** At elapsed second 500, an attack already had timestamp 400. The original Quick Attack changed it to 325. Ordinary Prepare kept 400. StarDroid kept its existing timestamp with either instruction. The test verified scheduling, not when units reached the enemy.

Comparison — PC 0x45BD7B–0x45BDAB. Custom AI instruction 100.

**#324. A valid worker guard request stops the rest of a custom AI script.** Guard Resources accepted an SCV, Drone or Probe on PC and proceeded to the following grant. StarDroid stopped the script as unsupported for each worker. Both proceeded when the requested guard was a Marine. The stock scripts use Marine or Zergling operands.

Comparison — PC 0x45C237, 0x45B260 and 0x462670. Native campaign_resources97.h.

**#325. An ally’s resource reservation fails to keep guards away.** After another player reserved a site with Allies Watch, PC skipped a subsequent Marine guard request there. StarDroid recorded the reservation and still assigned the guard. Both requested the guard when the site was unreserved. This combination was exercised in an authored script.

Comparison — PC 0x443A00 and 0x443590. Native ai_guard_resources97.

**#326. Resource guards go to a mineral patch and can skip an exhausted site.** On the test map, the recorded resource-area center was 64 pixels from its only mineral patch. PC assigned a Marine to the recorded center even after depletion. StarDroid assigned it to the patch while minerals remained and omitted the assignment after depletion. Stock skirmish scripts use this instruction.

Comparison — PC 0x45B260 and 0x462670. Native campaign_resources97.h.

**#327. Clear Combat removes a region’s persistent defense value.** After Guard All marked a Firebat’s region, Clear Combat returned the region to idle in both games. PC retained its defense-value flag. StarDroid cleared it. Revolution calls the stock Clear Combat script. The specific Firebat sequence was tested in isolation.

Comparison — PC 0x43A010, 0x439660 and 0x4390A0.

**#328. Place Guard uses the wrong mineral as the guard post.** With a town’s designated mineral at (1840,192) and the nearest patch at (1712,192), StarDroid assigned its Ghost to the nearer patch. PC used the designated patch and declined that mineral-site request if none was designated. Requesting the town center still worked. Stock Terran AI scripts use this Ghost/site combination.

Comparison — PC 0x45C212, 0x462E70 and 0x433190. Native ai_place_guard222.

**#329. Move Location can follow a rescued transport because of cargo belonging to its former owner.** Rescue a Dropship that retains a Marine owned by the previous player. A map action looking for that player’s Marine centered on the Dropship in StarDroid. PC fell back to the source location’s center. With the ship and passenger belonging to the same player, both followed it.

Comparison — PC 0x4C7460 and cargo search. Native Move Location.

**#330. A trigger can choose a different unit on the first frame of death.** Place a Marine in its death order beside a living Marine. PC Move Location centered on the dying Marine and a one-unit Modify HP action changed that Marine from 40 HP to 20. StarDroid centered on the healthy Marine and changed its HP instead. The controls agreed when both Marines were alive. The original one-Marine, 40% HP trigger from Patriot’s Blood was also run against the controlled pair. StarDroid reduced the healthy Marine to 16 HP. PC left it at 40.

Comparison — PC Move Location and Modify Unit Hit Points handlers. Native web/campaign.h and bwgame.h, trigger search and mutation.

## Briefings and results

**#331. A zero-duration briefing caption stays on screen.** A valid caption with duration zero was still visible after ten seconds of a 50-second wait. PC scheduled its hide callback immediately. An ordinary one-second caption expired in StarDroid. A scan of 64 stock briefings found no zero-duration caption with a nonempty string, so this one is a custom briefing case.

Comparison — PC 0x46CDD0 and 0x46C990. NativeCampaign.tick.

**#332. Long briefing captions scroll late.** With six lines, a 76-pixel viewport and an eight-second caption, PC held for four seconds, then stepped every 52 ms. At 4.1 seconds StarDroid’s automatic scroll target was still zero, and at 4.5 seconds it was under one pixel. This was measured with supplied line metrics.

Comparison — PC 0x46CDD0, 0x46C960 and 0x46C940. BriefingText.scroll.

**#333. The post-match tabs keep players in slot order.** With both players at equal outcome status, Unit scores of 50 and 100 put Player 2 first on PC. StarDroid kept Player 1 first. A Structure score of 200 against 2 put Player 1 first in both.

Comparison — PC 0x4B34D0. NativeResults and stats_text.

**#334. The post-match Spent total can be too high.** With 100 minerals and 100 gas gathered, and balances of 160 minerals and 10 gas, StarDroid reported 90 spent. PC reported 30. With balances of 10 and 15, both reported 175. This can affect missions or maps that grant resources.

Comparison — PC 0x4B2A90. Native stats_text and ResultTally224.

**#335. Post-match elapsed time assumes a fixed game speed.** For 10,000 frames and 670 active seconds, both of the tested PC clock paths displayed 11:10. StarDroid displayed 6:56. Both displayed 10:00 for 14,400 frames and 600 active seconds.

Comparison — PC 0x4B42D0 and 0x4A2CA0. NativeResults.

**#336. The results clock drops the hour field.** For the same 3,723 elapsed seconds PC displayed 1:02:03 and StarDroid displayed 62:03. At 125 seconds PC displayed 02:05 and StarDroid displayed 2:05. This is independent of how elapsed time was calculated.

Comparison — PC 0x4B435D–0x4B4383. NativeResults.

**#337. A shorter transmission can leave its portrait talking too long.** An eight-second Speaking Portrait action was followed immediately by a one-second transmission in the same slot. PC switched the portrait to idle after the transmission’s one second. StarDroid kept it talking for seven more seconds. Without the preceding action, both went idle after one second. The stock “Right.” line in The Big Push showed a 280-ms overrun in StarDroid after the PC portrait went idle.

Comparison — PC 0x44EE80. NativeCampaign briefing timeline.

## Sound and notifications

**#338. An attack warning can take focus from campaign dialogue.** Hit an offscreen friendly unit during a transmission. Both played the advisor warning. StarDroid also replaced the transmission’s last-event position with the victim’s, selected its alert portrait and added a sweep. The PC transmission guard preserved the dialogue’s focus.

Comparison — PC 0x48F230 and 0x45EFE0. Native add_alert.

**#339. Zerg unit-ready feedback waits until the birth animation ends.** The original issued the ready sound and green sweep when the morph completed, before the birth animation. StarDroid emitted neither at that point for a Zergling, Scourge or Hydralisk. Their notifications arrived at the end of the animation.

Comparison — PC 0x45DF0B. Native order_ZergUnitMorph and poll_events.

**#340. A twin-unit egg emits two completion notifications.** Zergling and Scourge eggs each produced two sweeps in StarDroid. PC announced once per egg, before creating its twin. A Hydralisk egg produced one sweep in both. The count measures events and sweeps. Audible duplicates also depend on the mixer.

Comparison — PC 0x45DF0B and 0x45DDA9. Native completion scan.

**#341. Spawn Broodlings sounds like a completed training order.** A local Queen killed an enemy Marine with Spawn Broodlings. StarDroid played the Broodling-ready voice, produced two completion sweeps and moved the last-event position. The original spell creates the two Broodlings without invoking production feedback.

Comparison — PC 0x4F4940 and 0x4F4A0E–0x4F4A2F.

**#342. A rescue can swallow an unrelated unit-ready notification.** A Barracks finished a Marine before a Ghost rescue in the same UI update. The Marine completed in both trials. Without the rescue StarDroid announced it and showed one sweep. With the rescue it did neither. The original sends the Marine notification during training, before this later rescue.

Comparison — PC 0x467A32 and 0x4A20B2–0x4A20DC. Native on_units_rescued.

**#343. Selection voices can repeat much sooner on high-refresh displays.** Ten 60 Hz render calls let the same Marine answer again after roughly 0.17 seconds. It also answered after 0.5 seconds without intermediate renders. PC’s response timer still had five ticks left at 0.5 seconds and expired at one second. The test cleared active audio to isolate the timer.

Comparison — PC 0x48F94C, 0x4D1CAE and 0x48E980. Native on_selection.

**#344. The under-attack warning timer can run six times too fast.** PC permits another area’s warning after ten seconds and the same area after twenty. At 60 Hz, StarDroid consumed the equivalent counters in about 1.67 and 3.33 seconds. This is a remaining timing difference related to earlier #96.

Comparison — PC 0x48F2AB, 0x48E9F0 and the 100-ms UI scheduler. Native poll_events.

**#345. Rapid menu clicks cut off or repeat the click sound incorrectly.** With the 763-ms stock click, PC played the first click, suppressed a repeat at 40 ms and overlapped another at 80 ms. StarDroid restarted its single channel on both repeats.

Comparison — PC 0x4BBAF0. NativeSurface.sfx and native/audio.h.

**#346. Changing Effects volume alters an already-playing menu cue.** Lowering Effects from 100% to 25% left an active PC click at its starting volume. StarDroid immediately reduced the active sample from 16,383 to 4,095 in the test. The original also applies a different volume curve to newly started cues.

Comparison — PC 0x4BC2C0 and 0x4BC320. Native front-end mixer.

**#347. A menu sound can continue across the score tally reset.** The original stopped previously playing clicks when a result tally started or finished. StarDroid stopped the tally channel alone, so the prior click continued playing.

Comparison — PC 0x4B43F0, 0x4B37CA and 0x4BBF50. NativeSurface score-count handlers.

## Battlefield and HUD

**#348. Zerg structures show the destination building’s maximum HP too early.** At the start of a full-health Hatchery-to-Lair morph the panel read 1,250/1,800 in StarDroid and 1,250/1,250 on PC. Lair-to-Hive and Spire-to-Greater-Spire showed the same defect. A Creep Colony starting a Sunken morph read 400/300 versus 400/400. The Spore Colony control read 400/400 in both. Only the numeric readout was compared.

Comparison — PC 0x4263E0 and 0x401400. Native order_ZergBuildingMorph, refresh_card and wire_display_type.

**#349. Losing Pylon power hides work already underway.** A Gateway’s queued Zealot and a Forge’s 97%-complete Ground Weapons upgrade both disappeared from the StarDroid progress panel when the buildings lost power. PC kept the training and upgrade panels active. Both showed the work while powered. This concerns what the player can see while production is suspended.

Comparison — PC 0x427890, 0x4268D0 and 0x426500. Native build_status.

**#350. Ordinary replays hide another player’s production and research.** Open a normal melee replay and select a building owned by the other player. StarDroid returned no production details for a Gateway training a Zealot, a Forge upgrading Ground Weapons or an Academy researching Stim Packs. PC selected the correct panel for all three replay buildings. It hid those details for a live opponent, as expected.

Comparison — PC 0x4278EE–0x4279A7. Native replay open, primary_selected and build_status.

**#351. Parasite highlights the wrong cargo.** Mark only a passenger with Parasite and load it into a Dropship. PC marked that passenger’s cargo frame. StarDroid left the frame ordinary. Mark only the Dropship and the behavior reversed. Tested with one-, two- and four-space cargo using a Marine, Vulture and Siege Tank. The uninfected and both-infected controls agreed.

Comparison — PC 0x424BA0–0x424DB2. Native cargo_status.

**#352. A hallucinated Overlord claims to provide eight supply.** The supply panel displayed Used, Provided, Total and Max for the owner’s hallucinated Overlord, including Provided 8. PC used its ordinary unit panel for the hallucination and its supply panel for a real empty Overlord. This comparison concerns the selection panel, not the army’s supply calculation.

Comparison — PC 0x427D30. Native create_hallucination, unit_details and NativeHud.drawDetails.

**#353. Unfinished gas buildings reveal the gas count too early.** At 50% construction a Refinery, Extractor and Assimilator each supplied “Gas 4321” alongside their build status to the StarDroid HUD. PC selected the construction-only panel for all three, and the gas panel when completed.

Comparison — PC 0x427924, 0x4260C0 and 0x426190. Native refresh_card and NativeHud.draw.

**#354. A Spider Mine shows a bogus armor upgrade.** Selecting the stock Vulture Spider Mine generated an extra armor row with icon 0, level 0 and no label. Its stock armor-upgrade ID is 60, which PC explicitly skips. A normal Marine displayed its armor entry in both.

Comparison — PC 0x426EE0 and 0x426CA6. Native unit_details and NativeHud.drawDetails.

**#355. Spider Mines and installation traps show a kill counter.** The StarDroid selection panel shows Kills for a Spider Mine and all six tested floor and wall weapon traps. Their original selection handler never draws a kill counter. A Marine uses a different handler and shows its count in both.

Comparison — PC stock status-function table, 0x426EE0 and 0x426F50. Native unit_details.

**#356. Custom maps can produce an impossible maximum-HP label.** With a Marine at 20 HP, changing its map-defined maximum to 40.5 produced 20/41 in StarDroid and 20/40 on PC. Changing it to zero produced 20/0 versus the PC fallback of 20/20. Both showed 20/40 with the normal maximum. Exercised through the native map-data write path.

Comparison — PC 0x4263E0 and 0x401400. Native refresh_card. Applied through the supported EUD unit-stat table.

**#357. The warned unit’s moving minimap dot uses the wrong color and duration.** Outside a transmission, an eligible warning changed the victim’s PC dot to red for eight UI ticks. StarDroid kept the ordinary owner-color damage blink for twenty. Both produced the separate stationary red sweep. During dialogue the ordinary damage blink was the correct PC control.

Comparison — PC 0x48F261 and 0x45F08B. Native add_alert.

**#358. Minimap units have the wrong footprint on small and large maps.** On a 64×64 map PC drew a Marine 2×2 pixels and a Command Center 4×4. StarDroid drew 4×4 and 8×6. On a 256×256 map PC drew both 2×2, while StarDroid drew 1×1 and 2×1. Both matched at 128×128. Measurements use the native 128×128 minimap before phone scaling.

Comparison — PC 0x4A3FD0. Native ui/ui.h, minimap unit draw.

**#359. Walking units move in larger steps on a small minimap.** On a 64×64 map, moving a Marine 16 world pixels moved its PC minimap dot one pixel. StarDroid kept the dot in place. This measures its left edge independently of its size.

Comparison — PC 0x4A3FD0. Native minimap unit position.

**#360. An enemy minimap dot can cover your own.** With Player 2 local and a visible Wraith from each player at the same position, PC drew the local Wraith on top. StarDroid drew the enemy Wraith on top. Drawing them separately produced the expected colors.

Comparison — PC 0x4A4AC0. Native minimap player draw order.

**#361. Following one player in a replay changes that player’s minimap color.** With recorded player colors enabled, PC used Player 2’s recorded palette entry 165 while following their vision. StarDroid used 117, the live local-player color. In a live match both used 117.

Comparison — PC 0x4A4AC0. Native minimap visibility and color handling.

**#362. Minimap pings expire early at high refresh rates.** PC advances the stock 20-frame ping once per 100 ms, giving it two seconds on screen. StarDroid expires it after 126 renders, which takes about 1.05 seconds at 120 Hz.

Comparison — PC 0x4A5847 and 0x4A4F10. Native minimap ping timer.

**#363. Minimap pings draw the wrong shapes even at the same animation phase.** A centered StarDroid ping changed 168 pixels on frame zero. Of those, 132 were transparent in the corresponding PC sprite. Frames 7, 13 and 18 also differed. Attack, completion and team pings share the drawing path. The reference was the installed game/blink.grp, compared before display scaling.

Comparison — PC 0x4A3870. Native indexed minimap draw.

**#364. Selecting a disabled Marine leaves its portrait idle.** Selecting a Marine under Maelstrom played the same stock button sound in both games. PC also requested the speaking portrait. StarDroid kept it idle. A healthy Marine spoke and animated in StarDroid. The original disabled-selection branch is shared with Lockdown and Stasis.

Comparison — PC 0x48F910, 0x45F032 and 0x45EA30. Native play_unit_ack.

## Build identification

| File | SHA-256 |
|---|---|
| Normal 1.9.43 APK, build 224 | `896ec4a10cdc7c9e003aedfe9a7d128dc02440714a7d22d3461a8bf55da7f723` |
| Matching source ZIP | `2f42c5125a4e34012fc8e1d8c2de6a9e8ab7d3e19a64a764a73ab30597e6ccdb` |
| Original PC executable | `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46` |

All 7,832 entries in the StarDroid source manifest matched their recorded hashes.
