# Original skirmish AI — build 161

Build 161 fixes a reproduced supply deadlock in Original non-UMS skirmishes. It does not change imported StarCraft AI scripts, their build orders, attack budgets, or campaign/UMS decisions. Easy/Normal/Hard behavior is outside the new recovery path.

## Reproduced defect

Two unmodified end-state saves from natural build 160 two-bot matches exposed the same failure:

| Match | Stalled unpaid reservation | Visible consequence |
|---|---|---|
| SC Terran vs Protoss, across layout | SCV queued a Supply Depot at a valid site, but kept colliding with another worker | 118 supply; Battlecruiser production and the next stock attack waited despite sufficient resources |
| SC Protoss vs Terran, near layout | Two Probes queued Pylons at valid sites while repeatedly failing their paths | 172 supply; Arbiter production and the next stock attack waited despite sufficient resources |

Both persisted during another 30,000 natural frames. The supply manager counted each unpaid worker reservation as forthcoming supply, so it never requested a replacement. This was not the 200-supply cap or an intentionally waiting stock script. A separate baseline experiment released only those unpaid requests; paid construction and subsequent stock attacks resumed without resource gifts, damage changes, or commands to attack.

A frame-by-frame trace also caught a flaw in an initial proposed recovery: the SCV repeatedly moved from x=570 to 596 and back at the same y=3450. Resetting a timeout for every pixel of movement never expired. Its target, building type and interruption flags stayed unchanged.

## Repair and limits

After a town's minerals are depleted, Original computer players now retain a small deterministic watch for an unpaid Supply Depot/Pylon placement. Advancing 32 pixels from the saved progress anchor, changing the destination, or changing the queued building resets its 480-frame timer. This tolerates the measured 26-pixel collision oscillation while allowing normal travel, including long journeys. Only an unchanged, interruptible, unstarted request is released; stock spending chooses the next builder and site.

Loaded, disabled, hidden, incomplete, dead or wrong-owner workers are excluded. Paid construction and current warp-ins are excluded. Generational unit identities prevent a dead worker's timer from cancelling a reused unit. This is a narrow repair for stalled unpaid supply reservations, not a general pathfinding rewrite or a stronger attack strategy. Zerg supply production does not use this worker-placement path.

The final automatic test restored the original 160 snapshots with no manual cancellation:

| Computer | Completed supply before → after | Main-town stock attack launches before → after |
|---|---:|---:|
| Terran | 118 → 182 | 5 → 7 |
| Protoss | 172 → 196 | 3 → 5 |

Each test saved midway through the timer, then replayed 6,000 continuation frames twice with identical synchronized hashes. The targeted regression suite passed 12,077 checks, including progress, target/type changes, 480-frame boundary, no refund for unpaid reservations, paid/disabled/loaded protection, stale IDs, excluded modes and invalid saved records.

## Compatibility

The watcher and policy are part of save schema 25 and synchronized hashing. Older live saves start with an empty watch and the new recovery enabled. Exact build 160 replays remain playable with the recorded 160 recovery policy disabled before simulation; seek checkpoints preserve that policy. New recordings and network matches use engine/protocol 161. Unknown replay engine versions are rejected.

The separate retained-state audit passed 121,545 checks: eight genuine 160 saves, 12,480 continuation frames, actual 160 replay playback/seek/continuation, current 161 replay/seek, schema bounds and atomic rejection of malformed saves. Campaign witnesses include SC Terran 4 and BW Terran 3. This checks those saved states, not every campaign mission.

## Natural two-bot survey

The sealed comparison contains 144 natural games and 14,656,680 simulated frames:

| Build | Flat games: natural endings / caps | Weave runs: endings / caps | Total frames |
|---|---:|---:|---:|
| 160 baseline | 25 / 35 | 0 / 12 | 7,311,936 |
| 161 candidate | 24 / 36 | 0 / 12 | 7,344,744 |

All 72 healthy-opening hash projections match 160; all six Hard controls retain identical final hashes and recorded metrics. Four Original flat-map games and one Weave pairing change their recorded late-game results. Fewer games ending before the cap is not an improvement claim: one repaired Protoss survives a match that previously ended in its loss. These observations and their source bindings are in `validation/ai-duels161.json`. The before/after survey includes 60 flat-map games per build: all nine ordered race pairings, SC and Brood War rules, three base/resource layouts, plus six Hard controls. Every game starts normally with finite 1500/5000 resources. There are no free armies, invulnerability, artificial losses or attack commands. Every run checks a 240-frame continuation from a natural frame 2400 save.

A further 12 runs per build use the unchanged bundled Weave map: all nine ordered pairings under Brood War rules, plus three full mirror repeats. The map declares RAWB/version 205, Desert terrain, 64×64 tiles, 1155 distinct tile IDs, four starts, 64 mineral fields and eight geysers. Standard non-UMS setup uses slots 0/1 and ignores UMS triggers. Repeated whole-game results and end-save hashes are compared exactly.

Weave also contains eight neutral Psi Disrupters in its THG2 section. Natural armies destroyed some; surviving blockers still obstruct access to some unclaimed resources. No speculative neutral-clearing strategy was added. Time-capped games, fully exhausted resources and stock-script waits are reported as observations, not automatically called bugs.

For healthy openings, the candidate's frame 8000 synchronized-state hash is compared against 160 after removing only the new policy hash tag for that one hash operation, and only if no watcher exists. No simulation runs under the temporary projection. Hard controls compare complete final state hashes and metrics. The historical `longestCombatGap` metric counts only own unit deaths; the report separately combines both players' loss counts and explicitly does not treat a no-death interval as proof of no combat.

This is deterministic host simulation coverage. It is not a phone performance benchmark, random-seed sweep, island-map survey or proof that every possible AI stall is fixed.

## Reproduction

Use licensed core MPQs in a private directory. Heavy compiles use `/tmp/stardroid-compile161.lock`. The runners bind source/dependency hashes, the exact delivered160 source archive, compiler output, map data, saves and logs.

```sh
python3 tests/run_ai_duels161.py --data PRIVATE_CORE --baseline-archive EXACT160_SOURCE --baseline --label baseline
python3 tests/run_ai_duels161.py --data PRIVATE_CORE --baseline-archive EXACT160_SOURCE --label anchored
python3 tests/run_ai_recovery161.py --data PRIVATE_CORE --label anchored
c++ -std=c++17 -O2 -I native-engine tests/extract_interface46.cpp -o build-native/ai161/extract161
build-native/ai161/extract161 app/src/main/assets/native/weave.scx "staredit\\scenario.chk" build-native/ai161/weave161.chk
python3 tests/run_ai_terrain161.py --data PRIVATE_CORE --label baseline --binary build-native/ai161/duels161-baseline --receipt build-native/ai161/baseline-compiled161.json
python3 tests/run_ai_terrain161.py --data PRIVATE_CORE --label anchored --binary build-native/ai161/duels161-anchored --receipt build-native/ai161/anchored-compiled161.json
python3 tests/run_ai_diagnose161.py --data PRIVATE_CORE --baseline-archive EXACT160_SOURCE
python3 tests/collate_ai161.py --label anchored
```

`patches/native-ai161.patch` is appended after the immutable 160 patches. The source-scope audit reconstructs 160, applies only this new engine patch and checks the result against the prepared tree. Save/replay/hash changes are separately bound in the compiled receipt and retained-state report.
