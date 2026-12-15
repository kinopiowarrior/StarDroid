# Wireframe GRP compatibility in test96

The real imported `wirefram.grp`, `grpwire.grp`, and `tranwire.grp` assets now back their classic EUD pointer reads at `0x0068C204`, `0x0068C1FC`, and `0x0068C1F4`. Each points into a separate deterministic virtual arena (`0x71000000`, `0x71100000`, and `0x71200000`). These are compatibility addresses, never process pointers.

Byte-exact reads expose each original file, with at most three zero alignment bytes at its end. The six-byte file header and original compressed pixel data remain immutable. Existing eight-byte frame headers may be edited, including positions, dimensions and offsets to pixel data elsewhere in the same imported asset. Native single, group and transport wireframe rendering uses these edits. Decoding rejects bad bounds and zero-length runs; output is clipped to its HUD tile. Original assets and global GRP tables remain unchanged.

Legacy subtract/restore memory readers can temporarily change read-only dwords and immutable bytes sharing a mutable frame-header dword. Player-pass completion and save validation require exact restoration of immutable bytes. Pointer redirection to arbitrary memory, added frames and changes to compressed pixel payloads are not supported.

Each asset is bounded to one MiB and 512 frames. Persistent edits occupy at most 4096 sparse dwords and are included in schema 9 saves and deterministic simulation hashes. Save candidates validate overlay addresses, state shape and immutable bytes before committing. Requested raster data is decoded with bounds checks during rendering. A malformed cosmetic frame uses its original stock raster and emits a diagnostic, cached by the exact authored header. Its raw edited bytes remain readable, saved and hashed. Header-keyed decoded caches and fallback counters are presentation-only.

The original Potatos map copies the valid group Marine frame into its SCV transport frame: pixel offset 1054 belongs to `grpwire.grp`, while the actual transport Marine data begins at 854. The seven authored overlay words are preserved. The valid single/group replacements render; the malformed transport replacement uses the stock SCV frame when requested. This does not claim to render the malformed authored transport graphic correctly. An unused malformed frame does not stop map startup or saving.

Static inspection of the caller-provided 1.16.1 executable (SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`) confirms separate loads: function `0x458570` loads `tranwire.grp` and stores its pointer at `0x68C1F4`, then loads `grpwire.grp` into `0x68C1FC`. The transport renderer at `0x4570C6` reads its frame offset relative to that asset's own base. The malformed header is not an absolute-pointer or shared-asset convention.

Primary format/address reference: [armoha/eud-book, commit fb21c468f412ec41a61ec0b5b920516efae7eaaa](https://github.com/armoha/eud-book/tree/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets), `Wirefram.grpPointer.md`, `GrpWire.grpPointer.md`, and `TranWire.grppointer.md`.

Run `tests/run_eud_graphics96.py --data CORE --map EUD_MAP --out OUTPUT` to compare actual asset memory, original native frame decoding, rendered substitutions, clipping, invalid overlays, save/restore and simulation hashes. The test requires caller-owned game archives and an EUD map; it does not bundle them.
