# Air repulsion reads in test101

The 1.16.1 pointer at `0x006D5CD8` now resolves to a bounded virtual grid at
`0x76000000`. Each complete DWORD projects four live native collision-cell
bytes into retail's fixed 171-byte row stride. The simulator's compact map
rectangle remains the single source of truth. Unoccupied cells outside that
rectangle are zero, matching the zero-initialized retail allocation.

CUnit `+0x14C` reads the existing native repulsion flags, direction, and cached
cell coordinates (`+0x14E/+0x14F`). All are readonly. Classic subtract-and-restore
readers use the existing temporary shadow and must restore every byte before
the trigger pass ends. Persistent collision-grid edits and the final incomplete
DWORD remain unsupported. There is no new state, save field, or hash projection.

The pinned 1.16.1 executable allocates `0x7239 = 171*171` bytes at `0x45315C`,
stores the pointer at `0x453166`, computes x/y cells by division by 48, and indexes
`y*171+x` at `0x4533A0` and `0x453401`. Allocation flag 8 is corroborated by
[Squall's memory declarations](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.hpp)
and its [zero-initializing allocator](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.cpp).
Squall is under the Unlicense. These are behavior references; no source was
copied. No original executable or DLL was executed.

`tests/create_eud_archive101.py` produces `eud-repulse-read101.scx`, an original
CC0 fixture with actual descending-bit pointer and indirect-cell readers.
`tests/native_eud_archive101.cpp` checks every complete grid DWORD, native unit
creation/count updates, readonly shadows, save/restore, and deterministic replay.
`tests/inspect_repulse101.py` verifies 17 exact static witnesses.

Bounce Ball's subsequent `0x68C234` dependency is separate: it reads the root
`rez/statres.bin` resource dialog and writes its packed left/top rectangle at
root `+4`. A correct adapter needs a real resource-HUD placement hook and saved
dialog state. Test101 leaves this unsupported instead of supplying a fake root
pointer. See `work/callbacks101/bounce-statres-next-gap.md` in the test workspace
for the original-map and primary-reference trace.
