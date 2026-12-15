# Universe startup boundary — test106 investigation

The unchanged Universe v2.053 map reaches an authored out-of-range Wait at frame 2. The fresh trace confirms the earlier layout hypothesis more precisely, but establishes no useful bounded classic-engine fix. No production compatibility behavior is changed.

Both Classic and Modern timing profiles follow the same path. These are timing profiles over the classic engine and imported assets; neither is a test of a newer 64-bit StarCraft client.

## Observed path

| Step | Actual authored data or execution |
| --- | --- |
| Wireframe detector | Trigger `0x1A1B3648` tests DWORD zero at the loaded wireframe allocation plus `0x0C`. |
| Loaded classic asset | The actual 306,897-byte `wirefram.grp` contains `0x02070000` at that offset. The engine reports those bytes faithfully. |
| Layout flag | Bit `0x8` at payload address `0x192AEB70` remains clear; the observed word is `0x200`. The original payload contains a setter for that bit, but this run does not execute it. |
| Guard | Trigger `0x1A1D9B04` tests the bit. Its original false-path next pointer leads to `0x193019F4`; its true-path action would replace that pointer to skip this node. |
| Authored constants | Original actions at `0x192D5DC4` and `0x192D5DE4` supply `0xFFFF1571` and `0x80000000`. Executed intermediate actions forward them into the next node. |
| Rejected action | Node `0x193019F4` sets Current Player to `0xFFFF1571`, then executes Wait with duration `0x80000000`. The existing explicit player-context boundary stops it. |

The invalid Current Player value is authored. It is not introduced by host sign extension, a timing-profile calculation or a damaged action decoder.

The pinned public [eudplib wireframe implementation](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py) uses this same zero-word test at wireframe pointer plus 12 for its `Is64BitWireframe` result. This strongly supports the inference that Universe's startup rejects the classic wireframe layout. The map's original high-level source was not supplied, and the map was not executed in a 64-bit client, so intent and full newer-client requirements remain unverified.

## Why accepting the Wait is not an ordinary compatibility fix

Static inspection of the pinned 1.16.1 executable confirms action 4 dispatches to `0x004C5250`. That handler indexes a byte flag at `0x6509B8 + CurrentPlayer` and a DWORD timer at `0x650980 + 4 * CurrentPlayer`, without a normal-player range check.

For this authored value, 32-bit address arithmetic produces:

| Access | Classic address |
| --- | --- |
| Wait flag | `0x00641F29`, outside the classic 1,700-entry CUnit array |
| Wait duration store | `0x00615F44`, CUnit index 1477 plus `0x0C`, the sprite-pointer field |

If the retail handler reaches its store, it writes `0x80000000` through that sprite-pointer field. A larger Wait timer range or a normal player fallback would not reproduce this behavior. Supporting the corrupt pointer path, returning a fake detector result, or skipping the action would conceal the actual boundary. None is implemented. Static inspection does not claim that an original retail run was performed or prove when it would fail.

## Reproduction and limits

`tests/run_universe106.py` copies the prepared engine into a disposable snapshot, adds observation-only logging, builds it under the supplied compile lock, and runs the original archive under both timing profiles. The hooks print values already consumed by the interpreter; they do not issue additional VM reads, change trigger data, or select a different branch. `tests/inspect_universe106.py` verifies the original constants, executed forwarding actions, detector/guard records, loaded asset bytes and pinned retail instruction witnesses.

The resulting `validation/universe-diagnostic106.json` explicitly distinguishes successful diagnosis from map compatibility. It records the actual tested engine version, original input hashes, production and diagnostic source hashes, and binary hash. The runner preserves original maps and production sources. Generated dumps contain caller-owned map and game assets and remain outside distributed source deliverables.

Run with caller-supplied game archives, the unchanged Universe map, the pinned retail executable, and the exact eudplib reference file named above. The reference file's SHA-256 is `251875cab643c6e396eb72afd79783613f97ca77c7a065be7a460d73d1df00b6`; its Git blob SHA-1 is `7077696c45bad3a446c8d3354965faef7516df8f`.

This investigation does not add newer-client layouts, arbitrary process pointers, Windows execution, or native UI callbacks. Universe remains an original-map failure in the corpus.
