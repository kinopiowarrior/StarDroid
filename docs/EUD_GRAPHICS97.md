# Additional bounded wireframe behavior in test97

Test97 preserves two more behaviors of the inspected retail GRP blitter:

- `0x80` consumes one compressed input byte while drawing zero transparent pixels. The decoder now skips this command and continues, bounded by the imported file length. Literal `0x00` and repeat `0x40` still fail safely; retail's inner decrement loops do not give those commands the same harmless behavior.
- A frame with zero height produces an empty raster before examining its line table, even when its authored pixel offset lies outside the file. This allows an authored invisible wireframe to remain invisible instead of being replaced by the stock fallback.

These decisions come from static inspection of the caller-provided 1.16.1 executable with SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. The transparent-run branch at `0x0040ACD3`–`0x0040ACE0` masks the run to seven bits and continues while output width remains. The height decrement/exit at `0x0040AC15`–`0x0040AC1B` occurs before the first line-table read. No executable was run to obtain this evidence.

The Potatos transport frame remains malformed. Its authored offset 1054 belongs to the group Marine frame, while the transport Marine data begins at 854. In the transport file, the first word at 1054 is 53,249. Retail adds that unsigned line offset to 1054 and reads its first compressed command at **54,303**, beyond the **51,203-byte** imported file. Twelve of its 32 rows start outside the asset. The retail caller requests the full 20×32 raster beginning at source `(0,0)`, so clipping cannot avoid the first bad read.

The actual retail pixels would depend on unrelated runtime memory or allocation padding. The port preserves the authored bytes for EUD reads, saves and synchronization, and retains the bounded stock-frame fallback when that malformed frame is requested. Replacing 1054 with 854 would be a map repair, not an exact rendering of the malformed authored bytes. The two decoder additions above do not claim otherwise.

The new `native_eud_graphics97.cpp` suite retains every imported-file assertion from the unchanged test96 suite and adds synthetic compressed-data cases for repeated empty transparency, native pixel output, row offsets, terminal clipping, zero-height hiding, zero literal/repeat rejection, truncated data, and an all-empty stream reaching the file boundary. Synthetic bytes replace only a temporary presentation copy; caller-owned archives remain untouched. The original Potatos seven-word overlay/save/fallback regression also remains in the suite.

Run a fresh build with caller-owned assets:

```sh
python3 tests/run_eud_graphics97.py --data CORE --map EUD_MAP --out OUTPUT
```

All test96 limits remain: only bounded frame-header overlays are mutable, compressed original pixels and file headers remain immutable, and unknown pointers do not become host-memory accesses. These changes add no canonical state or save fields.
