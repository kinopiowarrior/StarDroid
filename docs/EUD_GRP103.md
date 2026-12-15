# Mutable wireframe GRP data — test103

The three existing classic wireframe allocations now accept persistent edits to
frame headers, line-offset tables, and RLE pixel bytes. Decoding reads those exact
virtual bytes, so changes affect the native wireframe raster. This extends the
shared graphics adapter; there are no map-name, hash, or trigger exceptions.

| Imported allocation | Classic pointer | Virtual backing |
| --- | --- | --- |
| `wirefram.grp` | `0x68C204` | `0x71000000` |
| `grpwire.grp` | `0x68C1FC` | `0x71100000` |
| `tranwire.grp` | `0x68C1F4` | `0x71200000` |

Each asset remains bounded by its original imported size (at most one MiB).
The six-byte file header and trailing DWORD alignment padding remain immutable
at completed trigger-pass/save boundaries. The existing sparse-overlay limit is
4,096 DWORDs across all three allocations. Unaligned adapter writes, invalid
saved addresses, and allocation overflows are rejected.

Any changed word invalidates decoded frames in that allocation, including frames
that share pixel backing while keeping identical headers. Successful save restore
also clears the live cache after committing the restored state. The new regression
caught that latter case: candidate-state validation alone did not clear cached
pixels in the live UI. Overlays use the existing saved/hashed `graphics_words96`
state; no new GRP-specific serialization fields are needed.

Malformed frames preserve their authored bytes. The bounded decoder rejects bad
line pointers, truncated streams, and zero-length literal/repeat runs. The existing
presentation fallback renders the original frame and increments/logs its explicit
diagnostic; it does not change the map's bytes or certify correct custom rendering.

## Evidence and limits

`tests/native_eud_graphics103.cpp` retains the imported-asset assertions from
`native_eud_graphics97.cpp` and adds literal/repeated/transparent pixel edits,
line-table edits, shared-frame invalidation, unchanged-header cache replacement,
actual save/restore after newer cached pixels, output guards, malformed streams,
and immutable padding checks for all three allocations. It also exercises the
actual imported `grpwire.grp + 1054` byte that test102 rejected in Binggeul.
The runner records source, binary, asset, and optional migration-input hashes.

The final frozen-source suite passed 102,999 assertions, including the allocation
bounds checks and three genuine test102 save migrations. The receipt is
`validation/eud-graphics103.json`. Original-map progression belongs to the separate
corpus reports; these assertions alone do not establish that Binggeul is playable
or complete.

Optional `--migration-dir` checks independently exported test102 schema15 saves
for ordinary UMS, Classic EUD, and Modern EUD. It verifies new-field defaults,
frame/profile preservation, schema16 re-save, and 120-frame deterministic
continuation. This is a migration check, not cross-version replay compatibility.

The classic layout is corroborated by the pinned
[eudplib wireframe implementation](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py);
its exact reference hash is recorded in `tests/eud_graphics103_references.json`.
The production decoder builds on the already vendored OpenBW GRP format and
native rasterizer. No external implementation code was copied in this change.

This does not implement arbitrary world-sprite allocations, extend assets beyond
their imported size, or provide Remastered/64-bit wireframe layouts. Universe's
layout detector remains truthful and its provisional guard diagnosis remains open.
