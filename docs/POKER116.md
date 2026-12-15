# Poker diagnosis in test116

**The original map's slot sequence remains unresolved.** This work adds a reproducible diagnosis, not a production Poker patch or a modified map. A successful diagnostic run must not be reported as a successful Poker playthrough.

The original `[EUD]PokerDefense7SOLO.scx` has SHA-256 `15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37`. The native harness uses the original game MPQs and the unchanged map. No private input map or MPQ is included in the source package.

## Observed slot trap

The invincible player-index-0 Drone token starts at `(2512,3312)`. In the earlier private trace, a Move order to the Slots shop at `(2288,2856)` at frame 600 places it in the slot at `(352,3360)` by frame 700. Three Reavers occupy `(128,3552)`, `(224,3552)` and `(320,3552)`; their timer kills occur at frames 750, 790 and 830 in that trace. The card pools at locations 183, 252 and 212, centered at `(440,3592)`, `(504,3592)` and `(568,3592)`, remain empty. Payout waits for three cards at location 13, so the token remains trapped. The final harness records entry and payout timing explicitly because its main-card input and scenario context can change those frames.

Clicking enabled native Scarab buttons at frame 720 creates three Scarabs. They are consumed, but no pool cards appear and the slot does not resolve. Classic and modern timing reproduce the trap. A purchase at frame 4000, after Round 1, remains trapped through frame 9000 while Round 3 advances. A one-human network context also reproduces it. Historical test115 diagnostic logs show a similar failure, but their source-snapshot hashes were recorded after execution, not in a contemporaneous compile receipt; they are supporting investigation evidence. The source-bound current-test116 matrix is the authoritative assessment.

The original solo-disable trigger has disabled actions: this is **not evidence that slots are intentionally disabled in solo mode**. The active SOLO timed initializer enables entry. The protected code responsible for producing pool cards remains unidentified. These observations establish neither a map-authored fault nor a Windows-code incompatibility.

## Rendering and allocation checks

The black boundary and reel-window terrain is explained by the original data: raw MTXM 102 selects classic CV5 group 6, variant 6, then megatile 0. Its VF4 flags are all zero; VX4 selects minitile 0, and VR4 uses palette index 0, which is black. The newer Reaver pads (MTXM 26768) render correctly. Black terrain alone is not evidence of missing graphics.

Inspection of all 188 UNIT and 29 THG2 records found no missing preplaced card seed. Frame-zero missing records were closed owners 1–4 and start locations. In the historical instrumented test115 1200-frame allocation trace, 1178 native allocation attempts had 194 successes and 1029 trigger-create attempts had 45 successes. The 984 failures in both views were exclusively the intentional zero-next-free Marine error helper; ordinary creates succeeded. No create attempt targeted the three pool coordinates. This narrows the investigation but does not identify the producer.

## Reproducible assessment

`tests/run_poker116.py` compiles the native harness at `-O1` under the supplied compile lock, following the existing Poker native build paths. It runs these cases:

| Case | Timing | Mode | Purchase frame | Final frame |
| --- | --- | --- | ---: | ---: |
| modern-auto-early | Modern | Auto | 600 | 2400 |
| modern-auto-late | Modern | Auto | 4000 | 9000 |
| modern-manual | Modern | Manual Scarabs | 600 | 2400 |
| classic-manual | Classic | Manual Scarabs | 600 | 2400 |
| expanded-wireframe-manual | Modern | Manual Scarabs, expanded wireframes | 600 | 2400 |
| onehuman-network | Modern | One-human network | 600 | 2400 |
| seeded-isolation | Modern | Diagnostic seed | 600 | 2400 |

The default runs retain classic wireframes (option 0). The expanded-wireframe differential uses option 2 with manual Scarab controls; this does not change the app default.

The diagnostic seed inserts player-index-5 type-42 Overlords into exact pools 183, 252 and 212 at frame 730, before the timer. All three allocations succeed. This matches the evaluator's actual three-unit-42-at-location-13 clause and isolates downstream behavior. In the earlier private trace, a frame-841 text sample shows `Slots: Triple 7 Flush JACKPOT!` and `+1 each Token`. By frame 1200, the participating original Drone (ID 9817) is gone and a new Drone (ID 5612) appears near `(2536,3294)`; the untouched second original token (ID 9754) remains. The final harness samples every frame and records the first payout and actor-removal frames, rather than treating that earlier text-sampling frame as the exact event time.

The completed source-bound matrix records payout at frame 786 and the original token's removal at frame 813 in its seeded case. Native captures at frames 740 and 780 show the seeded units in the source pools and moving through the display area. All six unchanged-map contexts remain unresolved with zero pool/display units and the original token still at `(352,3360)`. The final report has `diagnosticChecksPassed: true`, `assessmentComplete: true`, `slotResolved: false`, `slotMachineOperational: false`, and `passed: false`.

This establishes that the seeded downstream sequence can evaluate cards, display payout text and remove the participating actor. It does not establish that the original map produces those cards. The harness requires removal of that original actor, the exact Triple 7 payout, three allocated pool units and visible movement of at least two display cards for `diagnosticDownstreamCompleted: true`. The third display card and payout can occur within one trigger pass, so all three need not survive to an end-of-frame sample. The seed changes only diagnostic in-memory state; its `slotResolved` and `mapGameplayAccepted` remain false, and it never counts toward original-map acceptance or slot resolution.

Payout assertions remove inline StarCraft formatting controls from a diagnostic copy of the text; the map's text memory stays unchanged. The first payout's unstripped text rows, joined by newlines, are retained as `payoutRawHex`, alongside the visible text and event frame, so color codes between `Slots` and `:` cannot hide the observed result.

Example (substitute local private input paths):

```sh
python3 tests/run_poker116.py --data /path/to/core --map '/path/to/[EUD]PokerDefense7SOLO.scx' --compile-lock /path/to/compile.lock
```

`--output` and `--report` select artifact destinations; the default report is `validation/poker116.json`. `--build-only` prepares the binary; `--skip-build` requires its source and binary hashes to match the saved receipt. The runner records the complete `native-engine`, `native` and `vendor` trees plus the harness, original integration helper, runner and Poker manifest. The report includes before/after source and map/MPQ SHA-256 hashes, binary and source-receipt hashes, commands, logs, parsed RESULT objects, and hashes for every generated PPM capture.

The report declares `assessmentOnly: true` and deliberately separates `assessmentComplete` and `diagnosticChecksPassed` from `slotResolved`. `slotResolved` and its alias `slotMachineOperational` require all six unseeded cases to resolve; the seeded case cannot satisfy them. `passed` is true only when both slot resolution and diagnostic checks pass. An unresolved feature has `status: "unresolved"` even if the runner exits zero because the diagnosis completed and its invariants passed. Any release-gate exception must retain that distinction explicitly.

This is host-native evidence. It does not establish a physical Android test, a multi-phone radio test, or a complete Poker playthrough.

The next useful causal reference is a working original-client run or replay of this exact map, or source that identifies its reel-pool producer. No such working reference is available in this workspace. Without it, inserting a guessed pool or altering the authored slot rules would hide the missing initialization rather than establish compatible behavior.
