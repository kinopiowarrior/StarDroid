# Shared EUD data support in test109

The new-map investigation adds four deliberately bounded contracts.

| Memory | Implemented contract | Native effect or consumer |
|---|---|---|
| `0x664980`, 96 WORDs | `units.dat` infestation result, indexed by unit IDs106–201; valid unit IDs0–228, packed masked writes validated before commit | The existing infestation order changes the damaged Command Center to the authored unit type, with a guard before consuming an empty result |
| 33 exact units.dat alignment DWORDs | Zero-initialized four-byte gaps proved by all54 column descriptors; bounded map scratch in the existing canonical DAT overlay | EUD arithmetic observes its exact bytes; these132 alignment bytes have no native gameplay consumer |
| `0x51CED0`, 999 DWORDs | Classic resident image-GRP pointers with bounded remapping to other owned GRP bases | New native images use the selected GRP; already-created images retain their existing binding |
| `0x6CDFD4`, one DWORD | Read fastest index6; an idempotent write of6 is accepted | The existing runtime uses index6 for gameplay; other selected-speed changes remain unsupported |

The infestation mapping changes actual gameplay. The original CC0 positive fixture orders a Queen to infest an enemy Command Center after replacing its DAT result with Barracks. The omitted-write fixture runs the same order and produces the normal Infested Command Center. Tests cover the complete96-entry layout, neighboring WORD preservation, all-or-nothing invalid packed writes, null-result consumption, synchronization hashes, save continuation and exact-frame replays in both timing profiles and solo/network cadence.

The33 four-byte padding slots are admitted because the pinned retail DAT descriptors bound them precisely; the new Def Mix map adds451 to0x661514 and then reaches the corresponding0x662094 gap. This is not a general unknown-memory store. Each value lives in the existing saved and hashed DAT override map; the preceding and following arrays retain their own contracts.

## Resident GRP reads

The general image-GRP view is distinct from the three mutable wireframe resources. It uses the exact `grp_t.source_bytes105` originals already retained by the native loader and bound to save/replay asset identity since schema18. It neither reloads an archive nor duplicates raw assets. A derived compact address directory allocates each distinct native GRP within `0x02000000..0x10000000`; aliases to the same imported object return the same pointer. The supplied game data occupies11,751,288 source bytes, well below the224MiB bound.

The resident representation follows the pinned1.16.1 loader at `0x0047AEFC..0x0047AF21`: the frame count uses its low15 bits, and each declared frame data DWORD becomes `(raw & 0x7fffffff) + allocation_base`. All other source bytes retain their exact values. Undeclared header-shaped bytes are never rebased. This does not revive the withdrawn nonempty undeclared-frame interpretation documented in test108.

Only owned allocations and their final DWORD alignment bytes can be read. GRPArray pointer writes accept exact nonempty owned allocation bases; null, interior and foreign pointers are rejected. New image creation and direct image-based UI consumers read the live alias; existing CImages retain their earlier binding. Each live binding participates in the EUD synchronization hash, including after the pointer table is restored to its original value. Legacy subtract-and-restore readers use the existing temporary read shadow; they must restore the exact value before a player pass can finish or a save can be made. Frame/pixel edits, arbitrary foreign pointer dereferences and larger graphics-client layouts remain unsupported by this general image view.

A valid explicitly stored GRPArray override key persists even after restoration to the original pointer. For that image type, an existing image may retain any owned binding reachable through an earlier remap, creation and later remap-back. Untouched types keep their original exact image-to-GRP association guard. Saved images still require owned GRP pointers, valid frame references and valid parent attachments. Unit or image creation is conservatively rejected while any GRPArray pointer has an incomplete destructive-read shadow, before RNG or pool allocation; ordinary DAT reads can still finish that transaction. This records that differing bindings are permitted; it does not pretend to reconstruct their chronology.

## Sources and reproducible checks

Primary authoring references:

- [EUD Book infestation column](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Units.dat-InfestationUnit.md)
- [YesSoundEnd](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Units.dat-YesSoundEnd.md) and [StarEdit availability](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Units.dat-StareditAvailabilityFlags.md)
- [GRP pointer array](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/GRPArray.md)
- [Selected game speed](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/GameSpeed.md)

`tests/inspect_common_reference109.py --reference CLASSIC_EXE --report REPORT_JSON` verifies the pinned retail executable SHA256, three exact DAT descriptors, initial padding bytes and the existing verified GRP loader instruction witnesses. It performs static inspection only and bundles no executable or private game assets.

`tests/run_eud_common109.py --data CORE_DIRECTORY --compile-lock LOCK_PATH` generates the original CC0 infestation and GRP-alias positive/control scenes, compiles the actual native engine and records complete input/source/binary hashes. The native suite independently compares every resident GRP DWORD against the imported source plus declared-pointer relocation, checks aliases and bounds, exercises temporary reader restoration, and runs infestation and rendered-GRP positive/control scenarios with save/replay verification. Original uploaded map advancement and map-specific controls are separately recorded by the uploaded-map harness; passing these focused checks is not a full map playthrough claim.

## Recorded out-of-scope behavior

Team Micro's first rejected write is at `0x5A49DC` (CUnit95+`0x84`), but the trigger is writing executable x86 instructions into death-table/CUnit scratch and function-pointer regions. Its packed words include bytes beginning `B8 90 6D 44` and code terminating with `FF E0` / `C3`, representing register loads, an indirect jump and a return. Adding ordinary queue-count storage would misclassify this program as supported unit memory. Arbitrary native-code execution remains outside the target.
