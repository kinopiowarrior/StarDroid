# Extended UMS capacity (build 93)

New Use Map Settings games use a bounded pool of 3,400 units. New melee and campaign games retain 1,700. Original classic replay files and saves from schemas 1–5 retain their original 1,700 allocation policy; restoring an old save does not silently add missing editor units. The caller's Lurker Defense SOLO 1.37 map has 2,248 authored records and 2,049 eligible units in the solo setup, so the new UMS policy admits the chooser that previously fell beyond the classic cap. The separate real-map progression report measures the actual chooser/wave/save/replay run.

The extra 1,700 slots form a second segment. All original physical slots, reverse allocation indices, and pointer-table order remain unchanged. UMS sprite/image/order pools grow from 2,500/5,000/2,000 to 5,000/10,000/4,000; bullets retain 100. Rendering/fog lookup arrays and the state copier cover the expanded pools, including a multiplayer guest restoring another player's snapshot.

Native IDs now use 12 index bits and 19 generation bits in a positive 31-bit integer. The Java bridge, control groups, cargo IDs, UI event caches, debug entry points, and simulation references retain all bits. Native selection/target/cargo commands carry 32-bit references through distinct opcodes 200–205. Native non-null references are never downgraded to classic five-bit generations: that would allow a stale command to target another unit after 32 slot reuses. Generation wrap remains bounded at 524,288 reuses per slot.

Original 16-bit command parsing remains explicit and retains classic 11-bit indices/five-bit generation semantics. New StarDroid replay command extensions require a valid version 92 footer; the footer records whether capacity was extended. Original classic files load at 1,700, while new app recordings use the capacity recorded in the footer. New app recordings with extended commands are intended for this app, not unmodified classic clients. Older app-specific replay footer versions continue to receive the existing version mismatch message.

Portable snapshot schema 6 stores pool allocation limits and 32-bit native IDs, along with the new persistent AI town/worker state. Schemas 1–5 migrate typed IDs after pool generations have been read, recovering the full current generation and translating ID-keyed UI/death caches. Stale old IDs resolve to null rather than a newly created unit. Old pointer references remain stable because the original pool segment was preserved. The fixture test is generated with independently compiled, unchanged source 92, including a unit at generation 67 and loaded cargo, groups, selection, AI references and event caches.

Replay admission also matches protected map traversal for opaque truncated WAV/editor trailers, preserving original map bytes. Truncated recognized gameplay sections still fail. Bounds, signed-jump cycle limits and EUD checks remain. Authored UMS computer owners 8–11 are permitted in map/replay metadata, but only the first eight player slots can issue commands. The unchanged Maze Defense map exposed the trailer mismatch; Lurker Defense exposed the extra-owner mismatch.

Validation:

- `tests/run_capacity93.py` builds an independent source 92 fixture writer and the candidate reader. It checks all 3,400 allocations and stable classic slots, old classic replay frame parity, save migration, state copying,32-bit command/cargo paths, AI state/hash restoration, guest fog snapshots and rendering, malformed references, replay/footer admission and CHK/EUD admission.
- Real Lurker and Maze chooser/combat/save/replay progression is covered separately by `native_ums_progress93.cpp` and its report. The source maps are external test inputs and are not bundled by this change.
- Lobby color save/replay/network hashing and expansion AI continuation have separate focused reports.

This is bounded capacity support, not EUD memory emulation or a promise that every UMS map completes. Android device performance and frame-perfect parity with the original closed-source engine are outside the host checks.
