# Bounded terrain asset writes in test97

The existing classic pointers now expose mutable, per-game portions of the real imported terrain assets. Original MPQ bytes and shared decoded image tables remain unchanged. The backing stores exact authored bytes in `eud_state95::terrain_words97`, including masked arithmetic writes; restoring an original word removes its sparse override.

| Classic pointer | Virtual backing | Supported writes |
|---|---|---|
| `0x006D5EC8` | `0x72000000` | CV5 runtime flag word at record bytes 2–3 and sixteen megatile references at bytes 20–51 |
| `0x00628458` | `0x72100000` | VX4 sixteen packed minitile references per 32-byte record, including horizontal-flip bits |
| `0x00628444` | `0x72400000` | VR4 palette-index pixels, 64 bytes per 8×8 minitile |

CV5 editor metadata, allocation pointers, asset extensions and unknown addresses stay unsupported. Subtraction readers may temporarily modify a mixed or reference word, but the completed trigger pass must restore immutable bytes and leave every reference inside the imported arrays. A malformed completed reference fails explicitly. No write becomes a host-memory pointer.

## Runtime effects and cached pathing

VX4 and VR4 edits reach the native world renderer and minimap. The renderer updates its per-game decoded copy from immutable originals, including the reversed pixel row used by horizontally flipped minitiles. Save rewind and restoring an original word invalidate this copy, so abandoned future pixels cannot remain visible. Rendering changes no canonical simulation state.

CV5 references are read live by the native ground-height query and creep graphic lookup. The background megatile cache, existing tile flags and path regions are separate data. A raw CV5 write does **not** invent a walkability rebuild, move existing units, change cached tile flags, or immediately substitute every ordinary background tile. CV5 flag writes preserve their authored runtime-table bytes; they do not rewrite already cached tile-state flags. Dynamic writes to VF4, tile-state arrays, background megatile caches and path-region structures remain outside this adapter.

This distinction follows static inspection of the caller-provided 1.16.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`:

- `GetTerrainHeight` at `0x004BD0F0` reads the selected CV5 megatile reference at `0x004BD134`–`0x004BD14D`, then the VF4 subcell flags.
- The cached megatile array is separately allocated at pointer `0x00628494`. `ProgressCreepDisappearance` at `0x0049C4C0` consults CV5 and updates cached display tiles; it does not rebuild the pathing graph after every raw CV5 write.
- The terrain/minimap routines access VX4 and VR4 directly. In particular, `0x004A3D40` samples VR4 palette byte 55 for the minimap, independently of the VX4 horizontal-flip bit.

The executable was inspected as data and was never run. Function identities are corroborated by the primary [teippi 1.16.1 function table](https://github.com/neivv/teippi/blob/master/src/offsets_funcs_1161.h) and [offset declarations](https://github.com/neivv/teippi/blob/master/src/offsets.h). CV5’s 52-byte record layout is also parsed by the primary [PyMS CV5 implementation](https://github.com/poiuyqwert/PyMS/blob/master/PyMS/FileFormats/Tileset/CV5.py).

## Bounds and persistence

The sparse overlay limit is 262,144 DWORDs. Each address must lie wholly inside the actual imported asset; the arena ceilings are 1 MiB CV5, 1 MiB VX4 and 8 MiB VR4. CV5 references must fit both imported VX4 and decoded VF4 counts. VX4 references shifted right by one must fit the imported VR4 count. Synthetic modern-ramp fallback entries do not acquire invented classic-memory addresses.

Save schema 10 serializes and hashes the sorted overlays. Schema 9 and older start with an empty overlay. Candidate validation uses independently loaded original assets before committing any live state. Successful restore invalidates the local renderer. Existing asset signatures already cover CV5/VX4/VR4 originals; no metadata is rewritten to manufacture compatibility.

## Verification

`tests/native_eud_terrain97.cpp` checks imported byte identity, native asymmetric pixel output and horizontal inversion, world/minimap changes, live CV5 ground height and creep lookup, separation from cached pathing, original-asset isolation, save rewind, masked writes, malformed addresses/references and fresh-game isolation. The unchanged terrain96 suite remains the historical read-only adapter test and is not presented as validating the new writable behavior.

```sh
python3 tests/run_eud_terrain97.py --data CORE_DIRECTORY
```

This coverage does not imply a full original-map playthrough or a physical Android test.
