# StarDroid 1.9.44 · follow-up audit

**48 additional differences from StarCraft: Brood War 1.16.1, numbered 365–412.** These are open in the private normal build 225. The earlier 60 cases, 305–364, were addressed before this sweep.

**Start with the script that can stop early (#394), the false confirmations on Heal, Infest and Load, and the worker checks.** Five findings concern only the contents of a command. The score overflow at #398 is a PC quirk worth leaving alone.

| Area | Count | Finding numbers |
|---|---:|---|
| Combat, abilities and worker commands | 14 | 365–378 |
| Command data only | 5 | 379–383 |
| Campaign and custom AI scripts | 11 | 384–394 |
| Mission and match results | 4 | 395–398 |
| Sound and error feedback | 10 | 399–408 |
| Minimap effects | 4 | 409–412 |

## What the tests establish

I ran StarDroid's engine, mixer, indexed renderer and Java results code on Linux. I also ran isolated x86 routines from the original PC executable with controlled inputs. I did not run the full Windows client or test on an Android device.

The targeting sweep compared 17,950 cases across 18 acting unit types, 30 requested orders and 85 target types, plus terrain. That count includes controls and deliberately forced states. Each finding below describes a separate observable difference. Several may share a cause.

An accepted click means the game sent an order. A spell can still fail later. A remembered building means its last visible image remains in fog. No test reveals a building the player has never seen. The AI checks compare the orders requested by small scripts. They do not establish the outcome of an entire mission.

## Combat, abilities and worker commands

| # | Test | StarDroid 225 | PC 1.16.1 |
|---|---|---|---|
| 365 | Use Heal on a healthy friendly Marine or a Vulture. | Sends Heal Move and plays a response. The Medic can start moving to the invalid target. | Rejects the click and asks for an injured organic ground unit. Both accept a friendly Marine at 20/40 HP. |
| 366 | Use Infest on a Marine or a Command Center at 1,500 or 750 HP. | Sends order 27 and acknowledges it. The later simulation check cancels it. | Rejects the target immediately. Both accept an enemy Command Center at 375 HP. |
| 367 | Click open ground with Infest armed. | Requires a unit and leaves the Queen without a new order. | Sends Move. |
| 368 | Click a remembered Command Center with Infest. | Requires a visible unit. | Sends order 28 with the remembered Command Center type. A remembered Bunker is rejected. |
| 369 | Aim Yamato at a remembered enemy building. | Rejects the click. | Sends order 114 for all 50 building types tested, including the Bunker and Hatchery. Damage was not tested. |
| 370 | Aim Lockdown, Parasite or Spawn Broodlings at the same remembered buildings. | All three stop at the visible-unit check. | Passes the stored building type to the order routine for each of the 50 types. A successful cast is a separate question. |
| 371 | Use SCV Repair on a remembered Hatchery, Extractor, mineral field or geyser. | Sends a repair approach order for each. | Rejects all four as non-Terran. Both accept a remembered Bunker or Command Center. |
| 372 | Use Gather on a remembered raw geyser. | Each worker sends a default order. | SCV, Drone and Probe each get the correct prompt to construct their gas building. Visible geysers already work. |
| 373 | Click another race's remembered gas building with Gather. | Accepts all six cross-race combinations. | Rejects all six. Each worker accepts its own race's gas building in fog. |
| 374 | Use Gather on a visible, owned gas building under construction. | Rejects all nine worker and gas-building combinations. | Sends Gather for all nine. The test ends before any gas is harvested. |
| 375 | Click terrain or a remembered building with Load armed. | A Dropship or Shuttle sends only a selection update. | Sends Move to the clicked location. |
| 376 | Click an enemy Marine with Load armed. | Both transports play a confirmation and show a ground circle. Neither picks up the Marine. | Reports that only the player's transportable units can be picked up. No positive response. |
| 377 | Try to pick up a friendly Marine after filling the last seat. | The Dropship and Shuttle both acknowledge the click without a pickup order. | Reports insufficient room. With one seat free, both engines send pickup order 94. |
| 378 | Place a Spider Mine on a tile with neither walkability nor creep. | Sends order 132. | Rejects it as impassable. The walkable and creep-only controls agree. Mine creation was not tested. |

## Command data only

The following five differences are visible in the recorded command or at PC dispatch. No change to a match result, successful cast or replay synchronization was established.

| # | Action | Difference |
|---|---|---|
| 379 | Patrol onto a remembered building. | Both send Patrol. PC retains its type. StarDroid writes the empty type, 228. This is separate from the live Patrol fix in #308. |
| 380 | Aim an area ability at a remembered building. | StarDroid drops the type that PC keeps for EMP, Dark Swarm, Plague, Ensnare, Psionic Storm, Recall, Stasis Field, Disruption Web and Maelstrom. |
| 381 | Use a flying transport's Unload cursor over a unit or remembered building. | Both send Move Unload. PC keeps a live reference or stored type. StarDroid sends coordinates alone for both the Dropship and Shuttle. |
| 382 | Give a valid Gather command to a worker. | StarDroid records a default click. PC issues explicit order 79 for a visible resource or 80 for a remembered one. The target is accepted in both. |
| 383 | Click a visible Marine with Place Mine armed. | Both send order 132. PC includes the Marine's reference. StarDroid sends only the clicked position. |

## Campaign and custom AI scripts

These checks use explicit script instructions. They do not test the built-in town manager's normal choice of defenders. The tests cover a Dropship, Shuttle, upgraded Overlord and Bunker where applicable.

| # | Test | StarDroid 225 | PC 1.16.1 |
|---|---|---|---|
| 384 | Run Enter Bunker with an SCV nearby. | Filters out the worker. | Orders the SCV to enter. A Marine is accepted in both. |
| 385 | Put the Marine 512 pixels from the only Bunker, within the script area. | Stops searching at 320 pixels. | Issues the entry order. At 96 pixels the engines agree. |
| 386 | Disable the nearer of two Bunkers. | Redirects the Marine to the farther one. | Tries the nearest and issues no entry order when it fails. The Android behavior may be preferable for unscripted play. |
| 387 | Run Enter Transport with a Bunker as the only carrier. | Ignores the Bunker. | Sends the Marine into it. |
| 388 | Request entry for five Marines at one Bunker or nine at one Dropship. | Reserves seats in advance and issues four or eight orders. | Issues five or nine orders. This does not increase actual seating capacity. |
| 389 | Run entry instructions on a Marine under Maelstrom. | Skips that Marine for each of the four carriers. | Requests entry. This does not establish that a disabled passenger can board. |
| 390 | Run Exit Transport with one passenger aboard. | Issues Unload, order 111. | Requests Move Unload, order 112, at the carrier's current position. This was consistent across all four carriers. |
| 391 | Run Exit Transport on an empty flying transport moving elsewhere. | Keeps moving toward (1500, 1450). | Requests Move Unload at (1050, 870), its position when the script ran. |
| 392 | Repeat Exit Transport on a Dropship already unloading. | Keeps the old Unload order in state 2. | Requests a fresh Move Unload. The eventual unload time was not measured. |
| 393 | Run Exit Transport on a loaded Dropship under Lockdown. | Keeps its old move order. | Requests Move Unload. The test does not assume unloading can happen during Lockdown. |
| 394 | Run vision on or off for Player 9 or 12, then give the computer 2,000 minerals. | Reports an invalid vision player, stops the script and leaves the computer at zero minerals. | Changes the vision bit and executes the grant. Both succeed for Player 4. The effect on stock missions is unknown. |

## Mission and match results

The lists below use zero-based player slots. The usual two-player case with scores 50 and 100 agreed. These are ranking differences on the Units results tab. They do not change who actually wins.

| # | Input | StarDroid order | PC order |
|---|---|---|---|
| 395 | Three unresolved players score 50, 50 and 100. | 2, 0, 1. Breaks ties by slot. | 2, 1, 0. Moving the leader changes the order of the tied players. |
| 396 | Winner scores 25, defeated player 200 and unresolved player 100. | 0, 1, 2. | 0, 2, 1. The unresolved player ranks ahead of the defeated player. |
| 397 | Human winner scores 100, defeated computer 200 and winning computer 10. | 0, 2, 1. Gives the winning computer priority. | 0, 1, 2. The two computer rows remain in score order. |
| 398 | Artificial high-score case with scores 1 and 268,435,456. | 1, 0. | 0, 1. The PC ranking calculation overflows. Preserve the Android arithmetic unless strict compatibility requires this quirk. |

## Sound and error feedback

For attacks below, both engines still send the attack order. The discrepancy is the warning, voice or message. StarDroid's active sound channel was measured directly. On PC I traced the requested sound or feedback callback. No physical speaker was involved.

| # | Test | StarDroid 225 | PC 1.16.1 |
|---|---|---|---|
| 399 | Attack a Wraith with a Vulture or a Tank in tank mode. | Plays a positive unit response. | Reports an unusable target, requests error sound 139 and skips the positive response. A Marine attacking the same Wraith agrees. |
| 400 | Attack a mineral field with a Marine. | Acknowledges the visible field and omits the warning in fog. | Reports a structure error when visible and an attack error when remembered. |
| 401 | Attack a Marine in Stasis. | Plays the ordinary Marine response. | Gives the Stasis warning and suppresses the response. |
| 402 | Use Mind Control on an owned Marine or Command Center. | Gives a generic failure or a building error. | Identifies ownership as the problem for both. |
| 403 | Use Feedback on an enemy Marine. | Reports an invalid target. | Explains that the target needs an energy pool. |
| 404 | Drain the caster's energy after opening Feedback or Defensive Matrix, then choose an invalid target. | Gives an energy warning. The mixer selected sound 158 or 157. | Reports the bad target first. Tested Feedback on a Marine and Matrix on a Command Center. |
| 405 | Click terrain with Lockdown, Yamato, Parasite or Spawn Broodlings. | Gives the same unit-required message for all four. | Uses each ability's target error. For example, Lockdown identifies the mechanical-unit restriction. |
| 406 | Cast Matrix, Irradiate, Hallucination, Restoration or Optical Flare on a mineral field. | Reports a structure restriction. | Reports an invalid target. |
| 407 | Aim the same five abilities at a Marine in Stasis. | Gives the Stasis-specific error. | Gives the general invalid-target error. Both reject the click. |
| 408 | Aim a spell that cannot use a remembered Command Center at its image. | Gives the same unit-required error. | Matrix and Irradiate report a structure restriction. Hallucination, Restoration, Feedback and Mind Control report an invalid target. |

## Minimap effects

The previous #357 fix distinguishes an eight-tick attack warning from a twenty-tick ordinary hit. The next tests checked what happens on individual redraws. They isolate the unit dot from the separate sweep at the event location.

| # | Test | StarDroid 225 | PC 1.16.1 |
|---|---|---|---|
| 409 | Hit a unit while the spoken warning is cooling down. | Cycles several colors and never returns to the normal dot during the first 20 ticks. | Alternates the normal dot with one secondary color. |
| 410 | Repeat the ordinary hit with no sweep or extra redraws. | Expires after two seconds. | Still has nine draws left at two seconds and reaches zero by four seconds. Extra redraws can change the duration. |
| 411 | Watch a fresh attack warning or a unit-ready notice with sweep updates active. | Changes the dot every 100 ms using a color ramp. | Holds each phase for two 100 ms updates and uses a single warning or completion color. |
| 412 | Hide the affected sprite for 25 redraws, then reveal it. | The ordinary hit indicator expires while invisible. | Keeps all 20 draws while hidden. Two visible redraws reduce the counter to 18. This was a controlled visibility test. |

## Verification and files

A clean extraction of the source reproduced all seven evidence files byte for byte. The trace archive includes a row index, the test sources and a checker for all 48 findings. An empty response, a selected unit, a queued order and a confirmed simulation result are kept distinct.

| File | SHA-256 |
|---|---|
| StarDroid-1.9.44.apk | `7fc8d34fad6fce47a957847a42ade1a7c9a3a9e4f4c4fbfa519d2d3a4f491d56` |
| StarDroid-1.9.44-source.zip | `fa68b6684caadb8699b3ac9ed5566ff068087772aeabff0d603e7a321e71dae5` |
| StarDroid-1.9.44-audit-traces.zip | `06b75376d218a5e738f8ed318935784d2ba1e18be1a29a772d79179a193495da` |
| Original PC executable supplied for comparison | `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46` |
