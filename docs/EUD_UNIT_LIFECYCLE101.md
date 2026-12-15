# Pending death and secondary-order fields in test101

Test101 distinguishes a pending Die order from a unit whose death handler has
already removed it from the world and player lists. This is shared CUnit
behavior; no map name or hash selects a special implementation.

## Pending Die

A Kill schedules order0. Before the death handler runs, the allocated unit still
has its sprite, player membership and visible/hidden/revealer membership. The
next native order dispatch reads the current order byte, so an owner-preserving
raw order edit during this interval can replace Die. Test101 admits that edit
against the actual list membership. It does not synthesize new list membership,
unit counts, a replacement unit, or a new unit identity.
The independent order-not-interruptible status bit is retained by a raw order
byte edit; the compatibility layer does not normalize it to match the new order.

The `CUnit+0xA0` DWORD combines build-queue entry4 in its low WORD and raw8.8
energy in its high WORD. Test101 permits real energy writes during pending Die.
The existing mixed-field reader continues to support whole-DWORD subtract and
restore arithmetic without editing the native build queue. Subsequent energy
changes are committed to native energy rather than retained in a read-only
shadow.

Dying owner-byte changes retain the bounded read-shadow contract. They must be
restored before the trigger pass ends; they do not transfer ownership. A raw
Die/state1 combination is not allowed to fake completion of native cleanup.
Once cleanup has detached the unit, order and energy mutation remain rejected.
Those later lifecycle cases require separate implementation.

Sniper Sanctuary II exposed both operations: its reader restores the DWORD at
trigger `0x191C78A0`, then its caller adds `0x01900000` and writes increased energy
at `0x191D3348`. Thus its earlier failure was not only missing read-only coverage.
Original-map outcomes are recorded separately in the test101 corpus receipts.

## Secondary-order position DWORD

`CUnit+0xE8` contains two raw secondary-order WORDs. BWAPI names them
`secondaryOrderPosition`; teippi names them `unke8/unkea`. The values are stored
and exposed byte-for-byte, including masked writes. They are not interpreted as
a primary movement destination or clamped to map dimensions.

Assigning a different secondary order clears both WORDs along with the native
secondary-order state/current-build pointer. Assigning the same order leaves
them intact. Initial unused slots start at zero. Retail initialization compares
the old secondary order with Nothing: a reused slot already set to Nothing
retains its dormant WORDs; a different old secondary order causes reset. Test101
preserves that distinction through free-slot saves, copies and reuse.
The same conditional reset also governs the secondary-order state byte and
current-build-unit pointer. Their dormant values are preserved with the order
identity, and ordinary copies remap the retained pointer into the copied pool.

Schema14 retains the new field and the dormant secondary-order identity, state
and build reference needed for reuse; older schemas initialize these additional
free-slot values to zero/null. Nonzero values contribute to synchronization
hashes, including dormant slots and their physical pool references. The
zero-only baseline does not acquire a new hash contribution.

## Evidence and tests

The pinned 1.16.1 executable is inspected as bytes and is never executed.
`tests/inspect_unit_lifecycle101.py` checks22 exact instruction witnesses and two
order dispatch targets, covering current-order dispatch, state1 transition,
census/list removal, secondary-order reset and conditional initialization.

Primary source references were retrieved through GitHub at immutable commits:

- [teippi unit lifecycle](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit_death.cpp), MIT.
- [teippi unit structure and secondary-order reset](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.cpp), MIT.
- [BWAPI CUnit layout](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWAPI/Source/BW/CUnit.h), LGPL3.

`tests/eud_unit101_references.json` records commit IDs, exact Git blob IDs,
SHA-256 hashes, source URLs and license identities. These are research inputs;
upstream implementation code is not copied into production.

The focused suite is `tests/run_eud_dying101.py`. Its original CC0 scenes exercise
an authored Kill followed by native energy/order edits, a separate Marine's movement
through the networking command path, saved continuation, replay from two viewpoints,
and compiled/raw animation equivalence over the complete normalized world.
Direct checks cover live and free-slot copying, list/census invariants, mixed
queue/energy arithmetic, post-cleanup rejection, field masks and slot reuse.
The final `validation/eud-dying101.json` receipt supplies measured results;
development runs are not final source-stable evidence.

The downloadable scene is `eud101-pending-death.scx`; its field-only companion
supports native harness assertions. Merely opening either map does not execute
every native regression assertion.

## Separate raw-status boundary

The test101 development probe of 336 Bound reaches a full-mask SetTo
`0x00A00900` at `0x0061B024` (slot1538, CUnit+0xDC), trigger `0x193571A8`,
frame4. This is a live Zergling, not a dying or free unit. The target includes
RequiresDetector and PassivelyCloaked together with NoCollide and Gathering,
and clears every other status bit. The latter two flags are already supported;
the complete status replacement is not. Native cloaking depends on linked-list,
counter, detection and sprite state, while other cleared flags can affect
completion and collision invariants. Test101 does not accept a partial write or
invent normal gameplay side effects for this raw memory operation.
