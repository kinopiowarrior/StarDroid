# Build 241 comparisons

From the source root, follow [BUILD-1.9.60.txt](../../docs/archive/BUILD-1.9.60.txt) and use the retail241 suite. The optional PC run requires the 1.16.1 executable matching the SHA-256 in compare236/base.py. Python Unicorn runs isolated x86 routines with test memory, deterministic inputs and intercepted side effects. The scripts never launch the full PC application.

The host probe uses a separate child process for each scene. It extracts its own tables from the supplied archives. Without the PC executable, the suite checks the recorded fixtures. Run Python with assertions enabled.

| Test | Scope | Result |
| --- | --- | --- |
| Automatic choice | 3,648 scenes, four PC seed and flag combinations each | 380 Medic and 172 Defiler outcomes corrected. 688 intentional differences for Mind Control |
| Cast preflight | 336 building and unit pairs, two owners, two possible targets | 1,344 checks. PC rejected the building and accepted the unit |
| Local warning | 546 scenes | 173 local timer or warning differences corrected. The next notification changed in 154 |
| Location actions | 2,192 scenes | 680 differences corrected. Kill and Remove are controls |
| Extra spell validity | 123 additional target types, 44 states each, 21 order IDs | 113,652 comparisons agreed |
| EUD guard | 185 paired scenes | Same results with rule bit 241 enabled and disabled in EUD mode |

Counts refer to test outcomes. Many cases exercise one underlying rule.

## Automatic choice

Each row of targets.txt holds 11 setup fields followed by the old order and slot, then the PC order and slot. The setup is caster, first and optional second target, scenario flags, variation, then three coordinate pairs. A guard order with no chosen unit represents no spell. The PC selector at 004A13C0 stops at order dispatch. The independent check at 00492140 exercises target eligibility before release. The 688 intentional differences include variations with an invincible building and building-only scenes. No claim is made about a spell subsequently landing.

The previous review listed 470 distinct examples. The 77 Medic examples and 57 temple examples now match the reference. All 336 building and unit examples retain the legal Mind Control choice. The fixtures also cover variations and already matching cases.

## Warning timer

Rows in alerts.txt contain the victim and container IDs, clock phase, and three elapsed intervals measured in 100 ms ticks. A negative container selects a hidden worker (-1), fog (-2) or an active control (-3). Two sets of four results follow, first for the earlier rule and then for the reference. Each records local suppression, nearby suppression, the global counter and the next warning request.

The native engine loads and unloads passengers using the normal transport APIs and hides and shows workers directly. The PC harness uses the active and hidden list operations, the clock at 0048E980 and the hit entry at 0048F230. It intercepts the warning request before playback. It does not measure the physical audio device, pathfinding, gas harvesting or the animation of moving into a building.

## Trigger actions

Rows in actions.txt contain the action number, type, first unit stage, modifier or count, wildcard selector, then the two old and two PC results. A second matching object stands farther to the right. First unit stages are alive (0), just given Die (1), absent from the index (2) or just given Die with zero hit points (3).

| Trigger | Scenes | Changed outcomes |
| --- | ---: | ---: |
| Set Doodad State | 144 | 72 |
| Set Invincibility | 624 | 312 |
| Give Units | 416 | 208 |
| Modify Unit Resource Amount | 112 | 56 |
| Modify Unit Hangar Count | 64 | 32 |
| Kill Unit At Location | 416 | 0 |
| Remove Unit At Location | 416 | 0 |

The PC dispatch table at 00512800 selects the action. Tests compare affected objects, flag writes, resource values or dispatch requests. Allocation, ownership transfer and death routines are intercepted where appropriate. Doodad checks run the disable, enable and toggle logic until order allocation or notification. For native hangar creation, the test also checks that pending-death cleanup leaves no ammunition attached. These are controlled two-object tests, with no assertion of complete trigger emulation.

## Release and isolation

Each release.txt record contains the caster, target, owner, controller, condition and a 21-bit PC validity mask in the order in release_pc.py. Some status combinations are synthetic. Each bit tests target validation only. EUD checks select one row for each combination of the grouping fields and changed or unchanged status. The harness sets the EUD flag in both runs. It does not execute arbitrary map programs.
