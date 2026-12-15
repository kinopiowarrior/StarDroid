# Portable Flingy DAT in build 95

The seven original 209-entry Flingy tables are projected onto native per-map `flingy_type_t` values. No virtual address is dereferenced as a host pointer.

| Field | Retail base | Entry width |
| --- | --- | --- |
| Sprite ID | `0x006CA318` | 2 |
| Top speed | `0x006C9EF8` | 4 |
| Acceleration | `0x006C9C78` | 2 |
| Halt distance | `0x006C9930` | 4 |
| Turn speed | `0x006C9E20` | 1 |
| Unused | `0x006CA240` | 1 |
| Movement control | `0x006C9858` | 1 |

Sprite IDs must be below 517; movement control accepts the three native modes, 0 through 2. Acceleration preserves the native loader's signed 16-bit fixed-point representation. Speed and halt distance preserve the native 32-bit raw fixed-point representation. Writes across packed entries are transactional, including masked writes. Only alignment bytes through the next dword boundary read as zero; the remaining inter-table gaps are unsupported, and nonzero padding writes fail.

The original table remains in `global_state`. Each map receives its own fixed-size copy, and both unit and weapon references resolve to that copy. A new unit or projectile uses the current DAT values when native Flingy initialization runs. Existing units retain their cached movement fields until a native speed refresh; DAT edits do not force an extra refresh. Native halt-distance calculations read the same per-map values.

The runtime records Flingy changes in the ordinary saved DAT overlay. Restore copies the captured baseline into the existing vector and then reapplies the overlay, preserving all live pointers. Save reference IDs resolve to the per-map table. EUD asset identity includes the immutable original Flingy fields, so later DAT edits do not change the map's signature.

`tests/run_eud_memory95.py` checks every field of every entry, raw representation, final-entry alignment, sprite and movement validation, rejected packed writes with no partial mutation, native speed/halt-distance queries, immutable-original isolation, and the three arithmetic edits extracted from the original G4 map:

- `0x006C9860`: subtract `0x200`, changing entry 9 movement control from 2 to 0.
- `0x006C9C88`: add `0x02940000`, increasing entry 9 acceleration by 660.
- `0x006C9F1C`: add `0xD55`, increasing entry 9 top speed by 3413 raw units.

The memory suite passed 20,931 assertions with unchanged source hashes on 2026-10-29. This uses synthetic native state and is not a claim of a complete G4 playthrough. The save suite separately checks snapshot rewind and map reset with original game assets.

## Reference provenance

The address/width facts come from [GPTP `SCBW/scbwdata.h`](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/SCBW/scbwdata.h), pinned commit `ce321f0fa83174aee741b91f1b2eaec30300773e`. The retrieved reference file SHA-256 is `be654257a1c62fc3af70b3dee8fefcd89e704658af2203d49f54d5a6da21258f`. The implementation is an independent native-field adapter using these layout facts and this engine's existing `data_loading::load_flingy_dat`; no GPTP source or original game data is bundled for this feature.
