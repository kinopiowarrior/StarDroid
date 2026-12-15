# Portable replacement pools (build 95)

This adapter implements the four exact linked pools produced by
[historical euddraft `plugins/unlimiter.py`](https://github.com/phu54321/euddraft/blob/c1169e19c896b494c28436d148bf8a05fa2214a2/plugins/unlimiter.py).
It translates the map's virtual free-list replacement into the native allocator;
it does not merely acknowledge writes or leave the map reading inactive STR bytes.

| Pool | Free head / tail | Record size | Replacement records | Preserved old native segment | Maximum native slots |
| --- | --- | ---: | ---: | ---: | ---: |
| Bullet | `0x64EED8` / `0x64EEDC` | 112 | 8,192 | 100 | 8,292 |
| Sprite | `0x63FE30` / `0x63FE34` | 36 | 65,536 | 5,000 | 70,536 |
| Image | `0x57EB68` / `0x57EB70` | 64 | 65,536 | 10,000 | 75,536 |
| Order | `0x64B2E0` / `0x64B2E4` | 20 | 65,536 | 4,000 | 69,536 |

The old native segment includes the original classic allocation and the build93
extended segment. Both index mappings remain unchanged. Replacement objects use a
third ascending segment so older save references are not renumbered. Previously
active objects survive installation and return to the new free list when freed.
Previously free and unallocated old slots are retired, matching replacement of
the old free-list roots. The replacement count is additional free capacity, not a
claim that every preserved old slot becomes available.

Installation validates every record: sequential previous/next pointers, zero
boundary pointers and zero payload. The sprite pool permits either the complete
[2016 unlimiter layout](https://github.com/phu54321/euddraft/blob/9f35076425f344d5a39f8e7442f65d73b0648191/plugins/unlimiter.py)
with zero sprite index fields, or the 2018 layout with `10000 + i` at record offset
`0x10`. Mixed or arbitrary index patterns are rejected. The unchanged G4 corpus
map uses the verified older zero-index layout. The complete allocation must lie within the immutable
virtual STR allocation at `0x191943C8`; the separately mutable displayed-string
pointer does not relocate it. Pools must not overlap. Only one complete
installation per kind is supported. Installation waits for the plugin's final
boundary write before changing native allocation. Incomplete installation cannot
cross a trigger-pass/Wait boundary or be saved.

Registered ranges stop being ordinary STR data. Supported free links and sprite
identity/position fields read live native state; unsupported object fields and
arbitrary object mutations fail explicitly. This prevents a later raw read from
silently receiving the original, now stale linked-list initializer. The retained
initializer is used only to validate saved descriptors. Original CUnit-to-CSprite
pointers resolve both classic and appended sprites.

Classic bullet (`0x64B2E8`), sprite (`0x629D98`) and image (`0x52F568`) table addresses
are verified against BWAPI. The original COrder table address has not been
verified; original order slots therefore use the documented portable virtual
range `0x38000000 + index * 20`, with dereferenceable live free links. This is not a
claim to support a hard-coded original COrder process address. New order pointers
use the map's registered STR allocation.

`0x64DEBC` is the bullet count, not an image-per-frame budget. The adapter retains
an unsigned offset from the actual native active count, so native creation and
removal still increment and decrement the authored virtual value. The existing
Halo Rockets threshold of 80 uses that virtual value. Other weapons remain
limited by available native pool entries; there is no invented general limit of
100 after pool replacement. This agrees with
[`more_bullets_yay`'s primary implementation](https://github.com/neivv/more_bullets_yay/blob/ba5d4873ad28ac2295282b8122b2c2915d0b3942/src/bullets.rs),
which identifies the counter as the Valkyrie-specific restriction.

Save schema 8 records descriptors, retired indices, count offset and native free
list order. It validates descriptors before allocating restored pools, skips
retired objects, accepts the exact final partial allocation block, and rejects
references to retired entries. Synchronization hashes include these same logical
values. Rendering caches grow to the actual sprite pool size; the focused fixture
also exercises native sprite index 70,535, selection, fog snapshots and save
restoration.

Focused validation is in `tests/run_eud_pools95.py` and its original CC0 scenario
generator. It covers exact replacement capacities, exhaustion/refill, original
active identities, native bullet count behavior, malformed initialization,
partial-block saves, trigger replay and high-index rendering. This is bounded
support for these verified historical layouts, not arbitrary pool ABI access,
machine-code execution, or unlimited allocation.
