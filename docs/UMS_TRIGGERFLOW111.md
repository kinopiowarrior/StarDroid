# Continued-game trigger results in test111

Raw trigger flag `0x02` means that its owner continues playing while unsettled opponents lose. The previous native implementation ignored that flag. Test111 implements it for ordinary triggers and compiled EUD trigger nodes, using the live Current Player at the start of each node. A previous EUD node can leave that value changed; the original engine resets it only when moving to another player list. Values outside the eight-byte result array are explicitly unsupported, with the existing optional recovery policy skipping only that result operation.

Result collection is separate from committed player results and starts empty on each trigger pass. Victory may replace an earlier pending Defeat or Draw. Defeat and Draw yield at their current action when that owner already has a pending Victory or continued-game result; later actions do not run past the blocked result. A committed continued-game result does not show an outcome popup or stop preserved triggers.

All-winner draws compare the original participating-player mask. That mask includes active neutral/rescuable slots and remains intact after players lose or leave and across saves. It now participates in the synchronization hash. Player leave/drop, EUD pointer input, chat editing/recipients and queued gameplay input remain available while the continued-game state is active; settled outcomes still close them.

## Evidence

`tests/inspect_triggerflow111.py` statically checks the caller-provided original 1.16.1 executable by exact SHA256 and instruction bytes. It is not executed or distributed. The witnesses cover live Current Player assignment, per-pass result clearing, result precedence and yielding, the original participant mask, commit-once behavior and the absence of an outcome dispatch for state 4. The published primary description is [the trigger record](https://docs.scmjs.dev/triggers/the-trigger-record/).

`tests/run_ums_triggerflow111.py` runs original CC0 ordinary/EUD fixtures in both timing profiles, compares exact replay frames and saved continuations, and retains the original UMS trigger suite for counters, Most/Least conditions, creation properties, hangars, death accounting, shared waits, hyper triggers and countdowns. The report binds the current source, binary, fixtures and caller archives. It does not claim full community-map or campaign playthroughs.

```sh
python3 tests/run_ums_triggerflow111.py --data ../game-data1161 --reference-exe '../private/recovered-inputs/StarCraft(1).exe' --compile-lock ../private/native-compile.lock
```

No new saved result representation is introduced: the existing player result and original participant fields carry this behavior. Other test111 changes raise the overall save schema to 20.
