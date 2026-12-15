# Construction image compatibility

The original Potatos Defense map reads `0x00661290` during its opening trigger. This is entry 120 of the 228 DWORD construction-animation image IDs at `0x006610B0`, not shield state or an arbitrary address to clear. The map adds values to fourteen construction-image records.

Primary address reference: [armoha/eud-book, Units.dat-ConstructionAnimation.md, commit fb21c468f412ec41a61ec0b5b920516efae7eaaa](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Units.dat-ConstructionAnimation.md). The native DAT decoder reads these 228 DWORD records after 1,332 bytes of preceding columns in `units.dat`.

The virtual-memory adapter updates each game's existing `unit_type_t::construction_animation` image reference. Ordinary building creation and `set_construction_graphic` already consume that field. IDs 0–998 resolve to loaded image types; the native None sentinel 999 resolves to a null reference. The native construction renderer uses its normal building image for zero or None. Values beyond that bounded image table are rejected before commit. No address becomes a host pointer, and the shared original DAT asset remains immutable.

Existing DAT overlays, baseline restoration, save validation and lockstep hashing cover this field. No separate schema or map-name exception is required.

The next Potatos read, `0x006626E4`, is also backed by a native unit field: addon placement. [Units.dat-AddonPlacement.md at the same source commit](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/Units.dat-AddonPlacement.md) documents 96 packed x/y pairs at `0x006626E0`, starting with unit 106. The native DAT decoder loads signed 16-bit coordinates from byte 12,196 of `units.dat`. The adapter preserves that signed representation in each game's `addon_position`; ordinary addon placement and spatial attachment checks consume the updated coordinates.

Run the focused regression with caller-owned assets and the original map:

```sh
python tests/run_eud_construction96.py --data CORE_DIRECTORY \
  --map 'Potatos Defense EUD.scx' --out CONSTRUCTION_RESULTS
```

It compares every virtual construction and addon record with the original archive's `units.dat`, applies the fourteen authored construction modifications, checks save/restore and lockstep state, exercises the native construction-image replacement and zero/None fallbacks, and rejects invalid and pointer-shaped IDs without partial mutation. It covers signed addon limits, real spatial addon attachment before and after coordinate changes, byte-masked writes, and immutable asset preservation.
