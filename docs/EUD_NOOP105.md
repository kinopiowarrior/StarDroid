# EUD stores across native unit-death phases

Test105 accepts an unchanged CUnit DWORD or masked byte write while the unit
is in the pending-Die phase or remains allocated in the native dead list.
Pending death requires a sprite, order state zero, and both native world-list
and player-list membership. A retained death-animation record requires Die/state1,
native dead-list membership, absence from the free list, and a successful typed
field read. The write changes no native field, list, count, order, or death timer.
This patch admits only unchanged values. Changing HP on retained dead-list records,
unknown fields, and free or unallocated slots remain rejected. Separate lifecycle
adapters govern actual mutations on still-attached pending-death units.

This corrects the ordering of two existing checks: other allocated units already
accepted `old == value`, but the pending-death field restriction ran first.
The new checks retain precise native identity and membership validation.
There is no new state, save field, map exception, or replay command.

Energy also remains a real 16-bit scalar on a retained death-animation record.
The incremental `native-eud-deadunit105.patch` permits its high-WORD writes at
CUnit+`0xA0` after the same native pool/dead-list validation, preserving the low
build-queue WORD. It does not transfer the unit or change its order, lists or
death animation. Native death updates continue until recycling; normal unit
creation then initializes energy for the new occupant. Existing unit saves
already retain energy. The lockstep hash now covers dead-record HP, energy,
status, wireframe byte and the previously covered unused WORD.

The pinned [GPTP Die-order reconstruction](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/orders/base_orders/die_orders.cpp)
and [teippi death lifecycle](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit_death.cpp)
separate pending death, retained death-animation objects, and slot recycling.
The supplied retail executable independently sets order state1 at `0x004794E9`,
starts Death animation before cleanup at `0x004795AB`, and moves the object from
player/world lists into the dying list at `0x0049E3F0`. Five byte witnesses in
`tests/eud_noop105_reference.json` are checked by `inspect_eud_noop105.py`.
The executable is not run or redistributed.

The unchanged original Sniper Sanctuary II reaches a real example at frame52,
trigger `0x191C78A0`, player1. Its action writes zero to `0x0060E680`, the HP
DWORD of CUnit1385. That Ghost belongs to player6, already has zero HP and
Die/state0, and is still attached to both native lists. The write is exactly
zero to zero. At frame53 the same write targets the same HP0 Ghost, now
Die/state1 in the native dead list, still allocated and absent from the free list.
The original map SHA256 is
`30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f`.

The next Sniper action at frame53, trigger `0x191D9F48`, subtracts `0x80000000`
from `0x0060E718`: the actual native energy/queue DWORD is `0xC80000E4`, so the
result is `0x480000E4`. This is a destructive energy reader on the same retained
record. The existing subtract/restore adapter continues to protect temporary
build-queue arithmetic; valid energy stores reach the actual native scalar.

`tests/run_eud_noop105.py` generates original CC0 regression maps and checks
unchanged full and masked writes, unchanged serialized world and synchronization
hash, out-of-range pending HP and actual retained-death HP rejection, ordinary death cleanup, pending-state save
continuation, and changed/free/unallocated/unknown-field rejection. An authored
trigger first zeros HP, kills the Ghost, then performs unchanged HP writes;
another trigger writes the same HP after native death-list detachment. Both timing profiles and
human viewpoints must produce exact replay hashes and save continuation.

A third original fixture adds the retained-death energy reader and a persistent
energy edit. Direct tests cover masked writes, unchanged queue bytes, complete
destructive reads/restoration, dead-energy hash coverage, saves, ordinary death
completion, free-slot rejection and normal energy initialization on slot reuse.

The combined test105 run also checks the subsequently admitted movement byte at
`+0x94` against its actual native value during the generic destructive reader.
The former blanket immutability assertion failed at bit 27 when the fixture's
movement byte changed from 10 to 2, as the movement adapter intentionally permits.
The corrected test requires the exact remaining movement byte, unchanged low
24 card/cloak bits, and unchanged native death-list membership at every step.
Every other field retains its exact immutability assertion; every field must
restore its complete native DWORD and clear its temporary shadow at the end.
The separate deadmovement105 suite exhaustively checks all 256 movement-byte
inputs and the admitted range. This adjustment changes tests only.

The unresolved-reader rejection case restores a genuine pre-fault save before
continuing the energy tests. A rejected trigger pass intentionally leaves later
pass-finalization transactions incomplete, including camera origin; repairing
only the read shadow is insufficient to make that faulted frame saveable. The
test checks the specific read-only-data fault, the shadow's restoration, and
the complete native world after restoring the earlier save.

The runner can also probe an unchanged original map and records any next explicit
boundary separately from feature-test success. A bounded probe is not a full
playthrough. The validation report contains the compiled source, binary, archive,
fixture and original-map hashes.
