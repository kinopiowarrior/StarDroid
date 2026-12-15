# Portrait initialization table in test97

WallDefense writes `0xFFFFFFFF` to `0x0051521C`. This address is the race-indexed **portrait-dialog initialization table**, not a help panel, network panel, or global command to hide the current portrait.

| Address | Imported retail baseline | Meaning |
|---|---|---|
| `0x0051521C` | `0x00110026` | Zerg portrait 38 and Terran portrait 17 |
| `0x00515220` | `0x0000003C` | Protoss portrait 60 and a zero padding halfword |

The two words have exact, bounded per-game backing. Masked writes and byte accessors preserve neighboring fields. A portrait ID of `0xFFFF` becomes the hidden initial identity. Unknown 16-bit IDs remain readable; the existing movie loader bounds-checks them against imported portdata before selecting a file. The trailing padding must be restored before a trigger pass or saved-state validation completes. Adjacent addresses are not admitted by this adapter.

## Native behavior

Static inspection of the caller-provided 1.16.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`, establishes the timing:

- `0x0045EEFB` clears the associated unit pointer. `0x0045EF09` reads the race's initial ID and `0x0045EF1F` copies it into the dialog graphic field. Initialization does not open a portrait movie.
- The draw callback at `0x0045E650` reads a separately initialized movie buffer. It does not reread the initialization table every draw.
- The active loader at `0x0045EA52` recognizes `0xFFFF`. Empty-selection and transmission-completion paths write that sentinel directly at `0x0045EBEB` and `0x0045ECAE`.
- Selected/talking and trigger/transmission paths get their portrait IDs from `units.dat`, independently of this initialization table.

The primary [teippi function declarations](https://github.com/neivv/teippi/blob/master/src/offsets_funcs_1161.h) identify `TalkingPortrait` at `0x0045EFE0` and `Trigger_Portrait` at `0x0045EDD0`. The primary [GPTP structure declaration](https://github.com/BoomerangAide/GPTP/blob/master/GPTP/SCBW/structures.h) identifies `BinDlg::graphic` at offset `0x24`. The exact numeric data and sixteen code/data witnesses are reproducible with `tests/inspect_portrait_init97.py`; the executable is never run or distributed.

Accordingly, changing the table during an existing game does **not** forcibly clear a selected-unit or transmission movie. The Android HUD reads the authored identity when constructing or reconstructing its portrait dialog, without loading a movie. The normal first target update then owns the active graphic, including clearing it for an empty selection. The same graphic state participates in subsequent portrait routing; it is not an unused copy of the initialization value.

Normal target updates also compare the currently resolved `units.dat` portrait ID. An authored portrait change therefore refreshes a selected unit's movie even when its unit type and talking status stay unchanged.

## State and tests

`eud_state95::portrait_init_words97` stores both words. Save schema 10 serializes them; older schemas restore the verified baseline. Lockstep hashing includes both words. Candidate restore validates padding and rejects nondefault state outside an initialized EUD game before committing live state. No new external asset or host pointer is introduced.

The native focused suite checks the actual WallDefense write, all race IDs, masks, native HUD query 45, unchanged active unit portraits, save/hash/rewind, bounds, padding rejection and fresh-game isolation. The Java suite runs the production `NativePortrait` class against small host Android/movie adapters to verify no movie is opened by initialization, hidden initial IDs do not suppress selected/transmission portraits, and same-type portrait edits refresh. These Java checks establish state routing and load behavior, not physical Android raster output.

```sh
python3 tests/run_eud_portrait97.py --data CORE_DIRECTORY
python3 tests/run_portrait_init97.py --java-home JDK_DIRECTORY
python3 tests/inspect_portrait_init97.py --exe STARCRAFT_EXE --output REPORT_JSON
```
