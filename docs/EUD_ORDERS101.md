# Raw orders.dat targeting and queue columns

Test101 adds two shared 1.16.1 memory columns:

| Address | Field | Raw entries | Native consumers |
| --- | --- | --- | --- |
| `0x664B00` | Use Weapon Targetting | 189 bytes | Ownership transfer, visible/hidden target cleanup, alliance change, spell validity, campaign AI target selection |
| `0x665700` | Can Be Queued | 189 bytes | Shift/queued order eligibility |

The loader preserves every imported byte, including values2–255. The engine tests zero versus nonzero. Packed DWORD writes and masked writes preserve neighboring bytes; Add operations can therefore leave raw2, as used by the Universe payload. The implementation does not normalize these writes to true/false.

Each map has separate mutable columns. Immutable global order descriptors and existing order pointers remain shared, and every affected native consumer reads the map-local column through one of two helpers. Initial values are copied when a map starts. The existing canonical `dat_overrides` table saves and hashes mutations; restore first resets both columns to their captured map baseline and then reapplies validated overrides. No additional save-state field is needed. Schema14’s asset signature binds the immutable imported columns; pre14 asset signatures retain their original format.

The three alignment bytes after each189-byte table read as zero and accept only unchanged zero. These are bounded padding identified by the original DAT descriptors and the reference image’s zero-initialized data section. Nonzero padding writes fail atomically. Other orders.dat columns remain unsupported; this feature is not a claim of complete orders.dat compatibility.

## Evidence

`tests/inspect_orders_reference101.py` parses the supplied 1.16.1 PE as data and never executes it. The pinned executable SHA256 is `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Eight static witnesses cover the two width1/count189 DAT descriptors, three ownership transfer tests, alliance cleanup, spell target selection, and the queue gate. Retail consumers compare the raw byte with zero. A direct-address scan finds no instructions referencing the two alignment tails; that scan does not prove absence of all computed indirect accesses.

Primary field references:

- https://github.com/armoha/eud-book/blob/master/src/offsets/Orders.dat-UseWeaponTargetting.md
- https://github.com/armoha/eud-book/blob/master/src/offsets/Orders.dat-CanBeQueued.md

The exact downloaded references and source hashes are recorded in `validation/eud-orders-reference101.json`. Native AI target selection is independently covered by the runtime suite; the static witnesses do not claim that this port’s AI policy matches retail AI in all respects.

## Runtime checks and included scenes

`tests/create_eud_orders101.py` creates two original CC0 scenes:

- `orders101-eud.scx`: authored targeting and queue DWORD Add operations produce raw2 for Mind Control and Consume; a preserved memory condition awards minerals when both values match. Move is queueable with raw2. The native harness issues two real movement commands, checks that the second queues, and records continuation/replay checks.
- `orders101-ordinary.scx`: ordinary non-EUD control retaining the same fixture units and a mineral trigger.

`tests/native_eud_orders101.cpp` also exercises all189 entries of both columns, packed/masked writes, raw0/1/2/255 in all seven native consumer sites, rejected padding writes and saves, global isolation, and fresh-match initialization. Harness-only cases cover ownership/alliance changes, hidden attackers, spell target validity, AI spell selection, and queued versus immediate orders. These are bounded regression cases, not complete community-map playthroughs or physical Android input tests.

`tests/run_eud_orders101.py` verifies both timing profiles in solo and network scenarios, saves while orders are active, and replays each run from multiple viewpoints. Its receipt includes exact fixture, game-data, production-source and executable hashes. Final check counts and continuation/replay totals are in `validation/eud-orders101.json` after the frozen source run.
