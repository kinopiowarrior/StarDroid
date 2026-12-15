# Dead Man’s Orbit — native QA for test 118

Frozen map SHA-256: `2a7a34c5cff933e864e3ed4b89b192703af239ae774632d98673858c5f395dd0`.
Acceptance receipt: `validation/orbit118.json` (SHA-256 `811fd450d7fe9ce394be8a862b2064c45a9146ae625b0f808839b7b6fb86879a`).

All 22 required native scenarios passed with unchanged source and input hashes. The test executable uses the production engine 117 implementation. No production native changes or test hooks were added.

## Ordinary player-command playthroughs

The strategy reads only the currently visible hand, hold flags, chips and shared Hull. It holds made groups/four-card draws, buys at most two redraws, and chooses the paid repair plan when Hull is at most 37 and at least 8 chips remain. It moves the Dealer onto the map’s real pads through ordinary command streams. It issues no combat micro and injects no cards, resources, units, health, outcomes or future RNG into these runs.

| Occupied human seats | Outcome | Final Hull | Simulation frames | Ordinary commands | Peak live units |
|---|---|---:|---:|---:|---:|
| P1 | All 24 waves cleared | 13 | 24,781 | 198 | 187 |
| P1–P2 | All 24 waves cleared | 26 | 22,804 | 332 | 271 |
| P1–P3 | All 24 waves cleared | 33 | 24,136 | 517 | 342 |
| P1–P4 | All 24 waves cleared | 40 | 22,932 | 648 | 426 |
| P4 only | All 24 waves cleared | 27 | 25,192 | 190 | 193 |

Unit peaks include map infrastructure and enemies; they are not a phone performance benchmark. These deterministic host runs took approximately 12.0–28.3 seconds each on the test host, with rendering and replay checks where applicable.

No-input solo play naturally lost on wave 9. Moving the defense away through normal orders naturally lost on wave 6. The latter produced a ground breach at frame 1280, before the battle timeout; enemies can reach the Vault without a forced loss or health edit.

Solo and sparse-solo victories, and both loss routes, reproduced their recorded commands with matching deterministic simulation hashes every 32 frames and at the final frame. Cooperative full runs use all occupied players’ real network command streams; separate tests compare every frame of 2000-frame runs across four local viewpoints and across sparse P1/P4 viewpoints. Midhand and midwave saves preserve exact serialized state and 400 frames of paired continuation in solo and sparse network contexts.

## Bounded diagnostic rules checks

These fixtures are explicitly separate from the full playthroughs. They set input cards or a boundary condition, then exercise the actual map evaluator, ordinary PLAY controls, combat or settlement triggers. They are not presented as player-earned wins.

- The independent poker oracle exhaustively classifies all 2,598,960 distinct five-card hands and matches the combinatorial distribution. The actual map agrees on 2206 inputs including all ten categories, wheel straights, non-straights, shuffled card orders and fixed-seed random hands.
- All ten evaluated hand categories produce their advertised real unit classes through PLAY, including Full House tanks, hero rewards, Royal units and suit Medics.
- All five HOLD paths avoid other pads. A single movement input returns the Dealer home without repeating. Held cards survive paid redraws; discarded cards are not dealt again that round. Redraws cost 2 then 4. Third, all-held and unaffordable redraws are rejected. PLAY rewards occur once.
- Four concurrent seats retain independent hands, holds and chips. RAISE voting checks 1/4,2/4 tie,3/4 and 4/4; minority refunds and clean/leaked payouts occur once. Repair costs, insufficient funds, full-Hull no-charge and the 40-Hull ceiling are checked.
- Fleet boundaries at 59,60,61 and 64 Men count the Dealer and exclude turrets. Crossing the bank threshold cannot grant both army and bank chips. Deadline folds respect the 64-combat-unit cap.
- Survivor refit restores real mechanical HP, Protoss shields and Medic energy. It does not repair Hull, revive a destroyed unit or replace an ordinary movement order.
- Map-authored combat data is consumed by real attacks; the test observes 12 damage and a real Medic healing a wounded unit. Wave 1 enemies spawn with actual HP 83/83/66/53 for 1/2/3/4 seats. A real leave does not rescale living enemies; the following three-player wave uses 72HP.
- A real P1 leave from a P1/P4 match updates the census, removes the departed Dealer, rescues a sieged tank via Neutral to the Station and leaves P4 able to advance waves.
- The actual delivered map is detected as EUD and Brood War required. Both solo and multiplayer Classic admission reject it while preserving the live game. Classic 1 and Modern 2 EUD timing advance real hands and waves with countdown/phase agreement.

## Captures and reproducibility

The receipt pins seven native framebuffer captures, their exact EUD text exports and selected-unit metadata, plus the capture manifest. They cover the initial selected Dealer and hint, a held hand, the REPAIR8 plan, normal/zoomed table views and normal/wide battle views. The native camera and HUD inset follow the production Android 1040×480 logical viewport. The separate `validation/orbit-hud118.json` gate binds those inputs and uses the production Android text/HUD painter for its composites.

A clean extraction of `dist/DeadMansOrbit-map-source-v1.zip` regenerated the delivered SCX byte for byte using only the distributed Python standard-library sources. No game archives or private helpers were available in that clean source directory.

## Limits of the evidence

These are automated host simulations and production-painter captures, not a claim of human multiplayer sessions or physical Android-device playtesting. The strategy proves a real route through all 24 waves for each supported seat count; it does not prove every deal, decision or random timing will win. The optional RAISE challenge and manual army positioning remain player choices. No arbitrary machine code, DLL support or production compatibility expansion is part of this map.
