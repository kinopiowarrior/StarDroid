# Image remapping in test104

`0x00669A40` is the 999-byte Images.dat remapping-selector table, not a writable RGB palette. Random Hero Defense's Modern startup writes `0xA8A8A8A8` to its first DWORD while staging encoded DAT data. Test103 rejected that write because it limited new selector bytes to 0–5. Test104 preserves all raw byte values in the existing bounded, map-local DAT backing. Packed and masked writes still validate the complete DWORD before mutation, including the final alignment byte. No map-name or map-hash exception is used.

Only image draw modifier 9 consumes this selector. The native renderer supports the eight declared selector records below and reports an explicit error if a visible remapped image tries to consume 8–255. An unused staging byte does not affect other image draw modifiers.

| Selector | Rendering |
| --- | --- |
| 0 | Existing portable identity behavior |
| 1 | `ofire.pcx` blend |
| 2 | `gfire.pcx` blend |
| 3 | `bfire.pcx` blend |
| 4 | `bexpl.pcx` blend |
| 5 | `trans50.pcx` blend |
| 6 | `red.pcx` blend |
| 7 | `green.pcx` blend |

All seven PCX blend tables were already imported for each tileset. Test104 enables the two missing selectors and uses the actual native pixel compositor. A source pixel chooses a blend-table row; the destination pixel chooses its column. The existing bounded zero/out-of-height behavior is retained. Selector 0 is an existing compatibility choice: the retail record has a null data pointer, so the identity behavior is not claimed as a reproduction of dereferencing that pointer.

## Capture, save, and synchronization

Retail image initialization captures the selected blend pointer. Changing Images.dat afterward affects subsequently initialized images, not an already initialized image's selected blend table. `image_t::remap_palette104` stores the portable byte identity of that selection; it never stores a process address. Initialization resets the field for reused images and captures the DAT selector for modifier 9. The renderer reads this captured field.

Schema 17 serializes the captured field for every saved image and local fog-image copy. The EUD synchronization hash includes it for every live, non-retired image; local fog presentation remains outside that shared hash. The existing DAT overlay serialization separately retains raw table edits. A new snapshot can therefore preserve two images with different captured selectors even when both share one current DAT entry.

For older snapshots, image decoding derives the captured selector from the candidate snapshot's DAT override and the immutable per-map DAT baseline. It does this while decoding the candidate, before the future live state is replaced. This avoids reading the discarded live DAT or the imported baseline when a saved DAT override exists. Non-remapped old images receive zero. Old snapshots had rendered against their current DAT entry, so this migration retains their saved appearance rather than trying to invent historical per-image pointer values that were never recorded. The separate schema-migration suite tests genuine test102/schema15 and test103/schema16 snapshots.

## Validation

`tests/run_eud_palette104.py` compiles the host native engine and imports unchanged retail MPQ data. It reuses `Timing speed and waits.scx`; it creates no new authored map. The report binds the binary, production/test/vendor sources, input map, and all three core archives by SHA-256. It verifies that sources and original inputs remain unchanged during the run.

The final integrated test104 run passed 1,245,366 assertions, including the retained 10,469 sprite/image checks. The added checks cover all 256 raw selector bytes; Random Hero's exact `0xA8A8A8A8` stage; masked writes; atomic rejection of final-table padding; actual image creation; DAT changes after creation; distinct captured values across save/restore; deterministic hash sensitivity; and rendering of every source pixel value through selectors 0–7 for all eight tilesets, three destination colors, both horizontal orientations, and five clipped positions. It compares output with independently imported PCX bytes and checks buffer guards. Undefined consumed selectors 8, 168, and 255 must reject before writing pixels, while the same unused selector on normal drawing remains harmless.

Run from the source root:

```sh
python3 tests/run_eud_palette104.py --data CORE_DIRECTORY --map 'Timing speed and waits.scx'
```

This focused result is not a completed Random Hero playthrough or a physical Android-device result. An isolated unchanged Random Hero Modern probe crosses the former palette boundary, then stops at frame 2 on a read of `0x006CDDC0` (trigger `0x1982E3E4`, player 1). Retail input handlers around `0x004D1940` update this mouse-input state alongside click coordinates at `0x006CDDC4`/`0x006CDDC8`; a deterministic multiplayer input implementation is a separate requirement. The final integrated boundary is recorded in `validation/eud-corpus-modern104.json`; no guessed zero value is supplied. Genuine old-save migration results are reported separately. Arbitrary blend-record pointer edits, custom blend allocations, RGB palette memory, and arbitrary image coloring-data pointers are outside this change.

## Primary evidence

The pinned [Teippi ImageType fields](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/dat.h) distinguish the draw-function and remapping bytes. Its [native image initialization](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.cpp) captures the selected blend data. Its [offset declarations](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h) define eight blend records, and its [image declarations](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/image.h) establish the 20-byte record layout.

The supplied retail 1.16.1 executable independently confirms the address and capture behavior: `0x004D5AE0` tests modifier 9; `0x004D5AE9` loads the selector byte from `0x00669A40`; `0x004D5AF0`/`0x004D5AF3` index the 20-byte records at `0x005128F8`; and `0x004D5AFA` stores the selected data pointer. The loader at `0x004BDE60` imports seven named PCX tables. The record names and input/reference hashes are in `validation/palette104-reference-receipt.json`. These sources were inspected for behavior; no third-party source text or retail executable bytes are redistributed.
