# Remaining-UMS audit, build112

This audit started from the delivered test111 source and checked the current trigger dispatcher, scenario callbacks, unit-order dispatcher, hidden-unit dispatcher, and documented compatibility limits. It distinguishes a missing implementation from a retail no-op, a dead branch, an intentional host adaptation, and an unperformed test. Handler presence does not prove exhaustive retail equivalence.

## Concrete work identified

| Area | Verified finding | Implementation owner/report |
|---|---|---|
| Infestation accounting | Actual Queen infestation changed the CC type and owner without the old CC death, kill, loss, and razing accounting. This can block ordinary Kills/Deaths/score objectives. | `UMS_ACCOUNTING112.md`, `native-ums-accounting112.patch` |
| Consume eligibility | Target validation rejected only Terran, incorrectly allowing own Protoss and non-Zerg critters. Retail requires Zerg. Corrected in the accounting patch with negative controls. | `UMS_ACCOUNTING112.md` |
| Original AI | Test111's95/113 bytecode handlers did not imply complete stock AI. The remaining retail region/attack/scout behavior and town/request behavior were substantive gaps, not documentation or testing limitations. | Build112 region/town implementation and its runtime gates |
| AI orders | AtkMoveEP, HarassMove, GuardPost, ComputerReturn are real retail handlers. Simply replacing exceptions with ordinary AttackMove would omit region completion, formation/retreat, guard home, and return behavior. | Build112 AI region/order implementation and its runtime gates |
| Cinematics | Compiled EUD trigger nodes did not support the ordinary cinematic skip path; blocking Center View needed the same node/cursor handling. | `UMS_PRESENTATION112.md` |
| Imported UMS scenario chaining | Set Next Scenario41 reached `NativeCampaign.next`, but `NativeSurface.advanceMission()` only consumed it for catalog missions. Imported solo UMS victories therefore ignored authored successors. | Build112 imported-map successor implementation and Java tests |
| Imported custom-campaign progression | Set Next Scenario reached native presentation state but was ignored for imported solo maps. Test112 resolves an imported successor after victory and preserves its identity across saves. | `scenario-chain112.json` |
| Consume eligibility | The old target check rejected Terran but incorrectly admitted some other non-Zerg units. Test112 requires a valid Zerg target. | `UMS_ACCOUNTING112.md` |
| CPU selection | Original script behavior needed a distinct fourth non-UMS CPU choice; keeping the easy/normal/hard meanings requires preserving the selection in configuration, saved games, and multiplayer/replays. | Build112 CPU option implementation and compatibility gates |

No completely absent meaningful ordinary CHK trigger condition or action was found in the native dispatch audit; that does not establish host/UI completion. Tracing Set Next Scenario41 through the Java consumer found the imported-map chaining gap above. Conditions1..23 and actions1..59 include the original unused/comment/control values; counting those as missing playable features would be misleading. The existing native handlers and historical regression fixtures cover real unit/resource/property/alliance/leaderboard/wait/result/AI/presentation actions. Exact unusual argument combinations still require evidence-based regression testing.

The original [Blizzard StarEdit FAQ](https://classic.battle.net/scc/faq/other.shtml) limits Set Next Scenario in multiplayer because successive maps cannot keep players synchronized. The firsthand [scmJS action reference](https://docs.scmjs.dev/triggers/actions/#set-next-scenario) describes choosing the successor after victory. Native catalog-campaign branching already consumes this action; imported single-player UMS was the missing host route.

## Findings that are not new missing ordinary features

| Apparent gap | Classification and evidence |
|---|---|
| Consume `todo: scores` | Stale comment. Valid Consume targets belong to the caster. Existing casualty callback records death/loss; retail0x488B6C suppresses same-owner kill credit. Build112 preserves this behavior and adds explicit regression coverage. |
| Visible BunkerGuard, Hover, UnusedNothing, DroneLiftOff, Teleport | The corresponding visible entries are `NOTVALID` in the original order dispatch reference. Hidden BunkerGuard already has its own working handler. Native CastRecall is a different order from the unused Teleport entry. |
| Later IncompleteWarping exception | Earlier dispatch invokes its actual handler and returns; the later case is unreachable. |
| Later hidden EnterTransport exception | Earlier hidden dispatch converts it to BunkerGuard or Nothing and returns. |
| Hidden ComputerAI / RescuePassive | Test112 adds the bounded ComputerAI route for loaded AI units through the existing BunkerGuard behavior. No ordinary native transition to hidden RescuePassive was established: normal loading uses EnterTransport, Give retains loaded orders, and `switch_rescue` skips loaded units. Revisit that state if a concrete ordinary map reaches it. |
| CarrierIgnore2 and Pickup4 exceptions | Real original handlers exist, but the current ordinary native input/order paths never assign these states. Raw/EUD order injection could request them. Their mere presence in the enum is not proof of an ordinary UMS blocker. |
| WarpIn exception | Retail has a real handler. Current native Protoss construction uses IncompleteWarping instead; no ordinary path assigning WarpIn was found. This needs an actual reachable example before claiming another missing construction feature. |
| Invalid MoveUnit destination with low byte0 | Outside valid original location IDs1..255; not an absent ordinary MoveUnit implementation. |
| Unhandled iscript default | The default rejection alone does not establish a missing stock animation opcode. The ordinary animation cases are implemented; modified unsupported bytecode is a separate scope. |

The original order-dispatch evidence is [GPTP orders_root.cpp](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/orders/0_orders/orders_root.cpp), blob `fbd7f9271e5544ba151ce3fd323543eeba52601a`. Independent stock-executable inspection supplied the AI-handler contracts at `0x478DE0`, `0x478EC0`, `0x4778E0`, and `0x478490`; these were passed to the region implementation owner. Those addresses identify evidence, not permission to replace functions without their dependencies.

## Adaptations, exclusions, and validation

Blocking Center View advances on the deterministic simulation clock instead of the original Windows message-pump/wall-clock loop. That choice preserves native multiplayer/save/replay consistency; it is an architectural timing adaptation, not an unimplemented trigger action. The original mission-specific cinematic skip restriction remains an original behavior, not a host defect.

Arbitrary Windows machine code/DLLs, arbitrary native callbacks/dialog controls, incompatible client-only layouts, and unrestricted allocator editing remain outside the agreed EUD target. Keys Movement and Bounce Ball remain explicitly skipped. These should not be silently folded into the ordinary UMS completion count.

Full winning playthroughs of all community/campaign maps, physical Android touch/keyboard behavior, and multiple physical phones over radio remain validation gaps. Passing focused host fixtures, load/render smoke runs, deterministic save continuation, and native replay does not establish those outcomes. A failed full playthrough can reveal another concrete bug; it should then be recorded and fixed rather than predeclared impossible.

## Reference reuse notes

- [neivv/teippi](https://github.com/neivv/teippi) is MIT-licensed (copyright2015Neiv, verified `LICENSE` blob `71b20fd74bde57dd53986dc31c4673119edb09f5`). `src/ai.cpp` blob `12665fa9d6bb15cbbbc7a21b05dbf16b64bd2893` contains guard, military, town, spending, and target management; `src/ai_hit_reactions.cpp` blob `0d2695458ea405390fca51b181139f5bbc1f31e5` contains damage reactions. Its plugin changes are not automatically exact retail contracts.
- [BWAPI](https://github.com/bwapi/bwapi) is LGPL-3.0 according to its repository license metadata. Its script-emulator sources are useful for names, operands, and known bytecode behavior; metadata alone is not a substitute for preserving applicable notices when copying source.
- The inspected [BoomerangAide/GPTP](https://github.com/BoomerangAide/GPTP) tree at commit `ce321f0fa83174aee741b91f1b2eaec30300773e` contains no LICENSE file. It was used as a factual reverse-engineering guide, not as copied implementation. Do not infer a permissive license from another GPTP fork.
- This audit did not establish an upstream OpenBW license from the repository metadata; no new license claim or source import was made on that basis.
