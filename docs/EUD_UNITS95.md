# Virtual unit memory in build 95

The EUD runtime maps classic 1.16.1 addresses to the current game state. It never
casts a map-authored integer into a process pointer. The CUnit table begins at
`0x0059CCA8`, with 1,700 entries of 336 bytes. The original CSprite range begins
at `0x00629D98`, with 2,500 entries of 36 bytes. EUD maps retain the classic
CUnit limit. Supported historical unlimiter layouts can install separate
replacement sprite, image, order and bullet pools; their validated virtual
addresses do not extend the original ranges. See [replacement pools](EUD_POOLS95.md).
Ordinary UMS games retain the existing extended capacity. Continuing the classic
CUnit address range to 3,400 entries would overwrite unrelated table addresses.

The physical unit index determines its virtual address. Native allocation keeps
the original initial order: index 0, then 1699, 1698, and so on. The next-unit
pointer predicts the actual next creation without growing the native pool.
Virtual free links include the unallocated tail of the lazily allocated native
pool. Inactive fields are canonical zero, so recycled objects never expose
unsaved stale fields from their previous occupant. Writes to inactive slots
fail explicitly.

Implemented live reads include unit and owner lists, hit points, shields,
energy, positions and movement, current orders and targets, cooldowns, unit
type, build queue, cargo identities, supported worker/building/hangar data,
status flags, spell timers and combat strength. Virtual sprite reads expose
type, color, position and the synchronized executing-player selection index.
They do not expose the local renderer's selection flags or animation timer.

Writable fields include raw fixed-point HP/shields/energy, owner, order/state,
targets, cooldowns, supported movement values, selected nonstructural flags,
construction/research countdowns, resource amount, rally position/target and
sprite color. Masks preserve neighboring bytes. HP and energy writes do not
apply ordinary trigger percentage limits. Ownership changes update native
player lists and counts while keeping sprite color separate. Position writes
update sprite coordinates and the spatial index. Invalid IDs, pointers and
structural changes are rejected before the supported mutation occurs.

Unit-type replacement, loaded/burrowed/cloak structural flags, arbitrary linked
list replacement, inactive-slot scratch storage and arbitrary sprite/image
memory writes remain unsupported. Those requests are not accepted as successful
no-ops. An address inside CUnit storage is not permission to execute a machine
code payload; the historical EndWar injection fixture is intentionally rejected.

## Extended-player supply records

The specific zero-HP Command Center supply-cap technique used by the Kerrigan
EUD fixture is supported for raw CHK owners 96–107, 132–143 and 168–179. The
record must match the bounded form: valid flags 28, valid properties 3, zero HP,
zero special flags, and no resources, hangar content or links. Other active
extended-player units remain unsupported.

These units occupy a safe physical neutral list entry, while their CUnit owner
byte preserves the original extended identity. Creation, completion, removal
and death counters project through the documented virtual tables. Native
player arrays are never indexed with the extended owner. The projection uses
the engine's counter events; it does not emulate arbitrary memory corruption
or claim compatibility with every EUP exploit. Normal ownership transfer ends
the extended identity and maintains both projected and ordinary counters.

The loader can burn these buildings during its two setup updates before frame
zero. A bounded callback forwards those deaths to the scenario runtime in both
live and replay loading, so projected losses and deaths are already present
when the first trigger pass executes. This callback leaves ordinary map setup
behavior unchanged.

## Validation

`tests/run_eud_unit95.py --data /path/to/original/game-data` builds the real
native runtime and runs the original CC0 settings fixture. It verifies all 1700
virtual slots across state copying and save restoration, actual EUD-trigger replay, free-list bounds and
next allocation, fixed-point and mask semantics, ownership/color separation,
target validation, atomic rejections, spatial movement, exact continuation
after save and deterministic recycled-slot reads. Final source/input hashes
and results are recorded in `validation/eud-unit95.json`.
The suite also generates original CC0 fixtures for all 36 admitted extended
owners and independently checks the virtual counter arithmetic across birth,
natural destruction, saved continuation and replay.

## Layout references

- [BWAPI CUnit layout](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/CUnit.h)
- [BWAPI CSprite layout](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/CSprite.h)
- [BWAPI engine offsets](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/Offsets.h)
- [EUD Editor next-unit pointer and field offsets](https://github.com/Buizz/EUD-Editor-3/blob/master/EUD%20Editor%203/Data/Lua/TriggerEditor/CUnit.lua)

These references describe data layouts. No original game executable, process
memory or game graphics are included with the implementation.


## CUnit button and movement readback

The dword at CUnit `+0x94` exposes the canonical per-unit button set in its low 16 bits, the native invisibility-effect count at `+0x96`, and the native movement state at `+0x97`. The button projection is shared with the selected-card query and custom-card renderer. Construction/disabled/NukeTrack states retain the documented projection limits in [EUD_BUTTONS95.md](EUD_BUTTONS95.md).

Older BWAPI/GPTP headers label `+0x96` as a boolean. The more detailed [teippi Unit layout](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.h) calls it `uint8_t invisibility_effects`; the same pinned [unit implementation](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.cpp) resets and distinguishes effect counts in its invisibility update. The native `cloak_counter` supplies that byte without reducing it to a boolean. The 36 native movement state values match the named `0x00`–`0x23` values in [BWAPI Path.h](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/Path.h).

This dword is read-only. Historical destructive bit readers may temporarily subtract/re-add its bytes through the validated restored-read shadow; they must restore the complete original dword before the trigger pass ends. Persistent writes to unit button sets, cloak counters, or movement-state internals remain unsupported. The original G4 map's observed frame-498 dependency is this read operation.
