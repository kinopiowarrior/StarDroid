# Classic unit and minimap palette memory

Reviewed 2026-10-31 (Tokyo).

Test 101 maps all 96 raw unit-palette bytes at `0x00581D76..0x00581DD5`
and twelve minimap palette bytes at `0x00581DD6..0x00581DE1` to actual rendered
pixels. Each owner 0..11 has an eight-shade unit ramp and one minimap color.
Values are palette indices 0..255, not player/army color IDs. Map/lobby colors
still select initial rows from the imported `game/tunit.pcx` and
`game/tminimap.pcx` data. The immutable imported arrays are never modified.

The sprite renderer uses the sprite palette owner, including OverrideColor
images carried by another player's sprite. Normal, cloak and translucent
rendering remap the mutable ramp before blending. Icons and observer selection
colors use the same hook. Both minimap output paths use the mutable minimap
entry. Local units retain their separate green minimap pass; mineral/geyser
dots retain the separate cyan resource color.

`web/eud_minimap101.h` stores at most 28 aligned DWORD overrides. Reads and
Set/Add/Subtract/masked writes use generic EUD dispatch. No map filename, hash
or map-specific branch is involved. Baseline-equal words are removed from the
sparse overlay. Palette words participate in deterministic synchronization
hashes and schema 14 saved state; older saves clear the overlay. The internal
member remains named `minimap_words101` for schema/test continuity.

## Mixed DWORD boundaries

| Aligned address | Bytes | Contract |
|---|---|---|
| `0x581D74` | Self/alliance colors for owners 10/11, then owner 0 unit shades 0/1 | Prefix is reconstructed from actual current trigger-owner alliances. Only the unit shades may remain changed. |
| `0x581D78..0x581DD0` | Unit-ramp bytes | All bytes are writable. |
| `0x581DD4` | Owner 11 unit shades 6/7, then owner 0/1 minimap bytes | All four bytes are writable through one shared word. |
| `0x581DD8..0x581DDC` | Owner 2..9 minimap bytes | All bytes are writable. |
| `0x581DE0` | Owner 10/11 minimap bytes, then two padding bytes | Suffix is classic loader zero-fill; persistent suffix changes are rejected. |

Legacy full-DWORD readers subtract individual bits and restore them later.
The first mixed word supports a bounded transient transaction for such a
reader. Its genuine prefix remains visible during arithmetic; once restored,
the serialized first word contains canonical zero low bits and reads derive
the actual viewer-relative bytes. This prevents local-view prefix values from
entering synchronized state. An unfinished prefix transaction cannot survive
a player pass, Wait, public save or restore validation. Successful restore
clears transient state. This implements no persistent selection-circle edits.

The trailing mixed word likewise requires its immutable padding to be restored
at the pass/save boundary. Unknown adjacent writes remain unsupported.

## Primary evidence

- [teippi `src/offsets.h`](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h)
  declares self/alliance colors at `0x581D6A` and twelve minimap entries at
  `0x581DD6`.
- [teippi `src/sprite.cpp`](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/sprite.cpp)
  consumes the sprite player's minimap palette index, keeps a separate own-unit
  pass and resource handling, and uses self/alliance colors for selection circles.
- [EUD Book `MinimapColorTable.md`](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/MinimapColorTable.md)
  independently identifies the minimap address, count and palette semantics.
- Static inspection of the user's 1.16.1 executable, SHA-256
  `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`,
  verifies the 96/12-byte loads at retail `0x49B506`/`0x49B534`, the unit-ramp
  consumer `0x4984AD`, minimap consumer `0x4A4682`, and actual imported asset
  names. `0x49B870` derives selection-circle colors from viewer `0x512684` and
  its twelve-byte alliance row: self 0, allied 1, enemy 2. The adapter applies
  the runtime's established current-trigger-owner local-view context.
- BWAPI's pinned BWGame reference labels the two bytes after the minimap table
  as padding. The executable's `.data` section places those bytes in PE loader
  zero-fill, beyond file-backed data, and the palette load stops before them.
  No executable is run or redistributed. The reproducible static gate is
  `tests/inspect_eud_minimap101.py`; receipt
  `validation/eud-minimap-reference101.json` records input hashes and ten checks.

## Regression gates

`tests/run_eud_minimap101.py` compiles the actual runtime and creates four
original CC0 scenes. The native harness covers all 12 owners, all 256 values of
each of the 108 mutable bytes, all 864 masked bits, 196,608 actual unit-pixel
assertions, 3,072 indexed minimap cases and all 256 RGBA palette values. It also
checks cloak/translucent paths, OverrideColor, shared-word writes, immutable
asset isolation, own/resource precedence and synchronization hashing.

The authored cycle scene changes every mutable byte and executes complete
subtract/restore readers over all three mixed words. Saved continuation and
120-frame replay must be exact. Negative scenes leave unsupported prefix or
suffix writes across a pass/Wait and must fail. Native tests also cover
canonical prefix state, viewer-dependent reads, pending-transaction public-save
rejection, restore reset, unknown/unaligned/redundant/duplicate/excess overlays,
uninitialized state, atomic malformed restore and schema 13 clearing.

This establishes bounded palette behavior. It does not establish a complete
playthrough of Random Hero Defense or Sniper Sanctuary, or arbitrary adjacent
memory support. The final frozen gate passed 260,062 checks with source files,
original data and generated fixtures unchanged. Evidence is recorded in
`validation/eud-minimap101.json`.
