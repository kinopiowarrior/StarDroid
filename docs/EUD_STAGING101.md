# Raw unit weapon IDs, test101

Compiled EUD programs can use DAT bytes as temporary storage. Test101 preserves
all 256 byte values in the ground and air weapon-ID columns for all 228 unit
types. It resolves valid native weapon references only when the stored byte
represents an implemented weapon. This extends the raw hit-effect storage from
test100; it does not add new weapon types.

| Column | Address | Entries | Native meaning |
| --- | --- | --- | --- |
| Ground weapon | `0x6636B8` | 228 bytes | Weapon IDs0–129;130 is None |
| Air weapon | `0x6616E0` | 228 bytes | Weapon IDs0–129;130 is None |

Binggeul Turret Defense's original startup adds `0x000A0000` to the packed word
at `0x663798`. The unit226 ground-weapon byte changes from130 to140. Rejecting
the write immediately prevented the compiled bootstrap from continuing, even
though no native weapon operation had consumed that byte.

The per-map DAT overlay now retains raw IDs131–255 without constructing an
out-of-range host pointer. EUD reads, masked writes, saved overlays and hashes
preserve those bytes. Restoring an ID to0–129 or130 restores its normal weapon
or None meaning. Native pointer, dereference and boolean consumption of an
unsupported ID throws an explicit compatibility error. Enum/raw-byte reads
remain exact. This does not emulate adjacent out-of-bounds weapon memory in
the original executable.

The pinned1.16.1 instructions at `0x43133B` and `0x43138B` read unsigned bytes
from these exact tables; their consumers compare against the130 sentinel.
The static inspector also retains all test100 hit-effect dispatch and signed
collision-bound witnesses. No original executable is run.

`tests/create_eud_staging101.py` generates an original CC0 scene. It retains
raw140 and255 in an unused unit type, temporarily stages the active Marine's
IDs, and restores those IDs before gameplay uses them. The focused native gate
checks both columns, every unit row and every byte value, neighboring packed
bytes, valid pointer resolution, explicit invalid-consumption rejection, saved
continuation, real movement and replay from both human viewpoints. It also
reruns the unchanged test100 scene and its native checks.

```sh
python3 tests/run_eud_staging101.py --data /path/to/classic-game-data
python3 tests/inspect_eud_staging101.py --reference /path/to/StarCraft-1.16.1.exe --output validation/eud-staging-reference101.json
```

The receipts distinguish current source/input hashes from development results.
The separate map pack contains the positive scene; no original game data or
executable is included.
