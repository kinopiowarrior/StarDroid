# Terrain stores in test99

Test99 adds three shared StarCraft 1.16.1 terrain memory views. Each view preserves the original store's role. They do not automatically rebuild the independent path-region graph.

| Classic pointer | Bounded virtual address | Contents and live consumers |
|---|---|---|
| `0x005993D0` | `0x72200000` | Original VF4 minitile attributes: sixteen 16-bit words per megatile. Native ground-height and partial-cell placement/walkability queries read the per-game overlay. |
| `0x00628494` | `0x72300000` | Current cached megatile words, one per map tile. World/minimap rendering and partial-cell walkability read this live array. The high marker bit remains readable; consumers mask the low 15-bit index. |
| `0x006D1260` | `0x72320000` | Current packed tile state: visibility byte, exploration byte, then the 16-bit tile flags. Native vision, creep, placement and walkability use the live state. |

Reads and masked writes are bounded by the actual imported VF4 length or current map dimensions. On odd map areas, exact byte/word access and masked writes can reach the final cached WORD. A full DWORD crossing the allocation end still rejects; no heap-padding bytes are fabricated. The virtual arenas never expose host pointers. Pointer cells retain the existing subtract-and-restore read shadow; they cannot be persistently redirected. VF4 retains every authored 16-bit attribute, including unknown bits, without changing the imported asset or global decoded tables. Synthetic ramp extensions are not represented as invented VF4 source bytes.

Completed cached references must identify a real decoded VF4 and graphics megatile. Trigger passes may temporarily write invalid references for destructive reads, but an un-restored invalid reference is rejected at the pass boundary. Native queries/rendering use checked access if they consume an incomplete reference earlier. Saved invalid references are rejected on a candidate before the live world changes.

VF4 is stored in the existing sparse terrain overlay. Cached megatiles and tile state already belong to the serialized simulation world. Test99 also includes these live tile arrays in the EUD multiplayer hash. Save rewind restores all three stores; no derived VF4 cache can retain abandoned future attributes.

## Pathfinding semantics

The earlier phrase “terrain writes do not rebuild pathfinding” described a boundary, but could imply a missing automatic feature. The original game keeps raw graphics, VF4, cached tile flags, and path regions separate. A CV5/VX4/VR4 graphics edit does not itself request a path rebuild. Neither does an ordinary memory write to VF4 or a tile-state word. Automatically rebuilding the graph after those writes would change retail behavior.

This build supports the new live queries and stores. It does **not** add direct mutation of the native path-region structure, execute machine code calling the retail region builder, or promise that arbitrary changed walkability updates every existing long path/contour. Maps must use behavior actually supported by the compatibility engine. Existing region identities and live path pointers remain stable after these raw writes.

## Evidence and tests

`tests/inspect_terrain_reference99.py` verifies 22 exact instruction witnesses in the supplied 1.16.1 executable, pinned by SHA256. It never executes that Windows file. The witnesses verify:

- VF4 allocation at `0x5993D0`, 32-byte entries, and the height consumer at `0x4BD0F0`.
- The live tile-state and cached-megatile walkability chain at `0x42D586`–`0x42D5EA`.
- Low15-bit index masking in walkability and minimap rendering.
- Separate cache/tile-state initialization and the independent path allocation at `0x6D5BFC`.

The primary [teippi offset declarations](https://github.com/neivv/teippi/blob/master/src/offsets.h), fetched blob `b2e03638be3fdb11fa40043370e8f5c2fddf7d6b`, independently name the cached megatile, tile-state and path pointers. These identities supplement the exact executable bytes; they are not a retail gameplay execution claim.

`tests/run_eud_terrain99.py` retains the original test97 graphics/height/creep tests and adds full VF4 byte comparison, packed-array views, masks and boundaries, native placement changes, independent graph preservation, native world/minimap output, save rewind, atomic malformed-save rejection, odd 33×33 allocation tails, and ordinary movement. An original CC0 map performs the actual EUD writes in triggers and exercises 240 simulation frames, 160-frame saved continuation and 720 frame-by-frame replay checks across three viewpoints.

```bash
python3 tests/run_eud_terrain99.py --data /path/to/retail-data
python3 tests/inspect_terrain_reference99.py --reference /path/to/StarCraft.exe \
  --output validation/eud-terrain-reference99.json
```

No physical Android test or completed community-map playthrough is implied by this focused fixture.
