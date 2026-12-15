# Imported image indices and logical camera tiles

The new read-only views expose original `images.dat` filename indices, not renderer addresses. All 999 entries of each DWORD column are mapped:

| Column | EUD address | Original file offset |
|---|---:|---:|
| GRP filename index | `0x668AA0` | 0 |
| Shield overlay index | `0x66C538` | 13,986 |
| Attack overlay index | `0x66B1B0` | 17,982 |
| Damage overlay index | `0x66A210` | 21,978 |
| Special overlay index | `0x667B00` | 25,974 |
| Landing-dust overlay index | `0x666778` | 29,970 |
| Lift-off overlay index | `0x66D8C0` | 33,966 |

God Tower's `0x66D3DC` read is shield entry 937. The views support temporary destructive-reader arithmetic and masked restoration through the existing read-shadow mechanism. Persistent writes still fail at the trigger-pass boundary; they do not mutate imported assets, local native image definitions, or host pointers.

`0x57F1D0` packs logical camera tile x/y into two WORDs. The low WORDs at `0x628498` and `0x6284AC` expose the same x/y individually. They come from the synchronized camera for the executing player, independent of screen resolution, zoom, or the local spectator's physical viewport. This extends the existing logical 640×400 camera ABI; it does not expose device renderer caches.

The inspected caller-provided 1.16.1 executable has SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Its image descriptor table at `0x514010` specifies all 14 file columns. Instructions `0x49C040`–`0x49C06B` copy the packed tile coordinates into the two low-WORD caches. Scroll updates and reset also write only 16 bits. The adjacent high WORDs are in the PE loader's zero-filled `.data` extent, and neither has an exact absolute operand reference in `.text`. This supports the zero high WORDs for the normal camera ABI; it does not justify arbitrary unknown memory being zero or emulate unrelated memory corruption.

Reproduce the static evidence without executing or redistributing the supplied EXE:

```sh
python3 tests/inspect_views97.py --exe STARCRAFT_1161_EXE --output validation/views-reference97.json
```

The focused native suite compares all 7×999 filename entries against the original imported file and checks masked destructive reads, original native/global fields, stable save/hash contents apart from explicit access counters, persistent-write rejection, and shadow-free save restoration. Camera checks cover all 8 players at four viewport sizes and three view scales, with deliberately different physical and logical camera positions.

```sh
python3 tests/run_eud_views97.py --data CORE --map EUD_MAP --out OUTPUT
```

These index and camera checks do not establish arbitrary image-file replacement, persistent filename-column writes, or physical Android output. The energy-reader and brightness adapters that share this implementation header have separate focused suites; this suite's count must not be presented as their validation.
