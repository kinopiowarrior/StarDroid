# Build 94: Lurker Defense terrain compatibility

The supplied **Lurker Defense SOLO 1.37.scx** uses newer Twilight terrain definitions absent from its supplied classic BrooDat. The first spawn route crossed raw tile 29687 at x480–511/y1056–1087. Build 93 substituted unwalkable tile zero, so Defilers stopped around x466 even with no units in the way.

The fix uses six specifically verified newer pieces. It does not make arbitrary invalid terrain walkable and does not rewrite the map archive, MTXM, units, or triggers.

| Authored tile | Placements | Modern megatile | Exact geometry |
|---:|---:|---:|---|
|29687|180|6849|All 16 minitiles walkable, low ground|
|30145|84|6949|All 16 walkable, middle ground|
|30388|96|6996|All 16 walkable, middle ground|
|30883|84|7085|All 16 walkable, low ground; upper-left 2×2 marked ramp|
|31122|96|7134|All 16 walkable, low ground; upper-right 2×2 marked ramp|
|15953|666|7719|All 16 unwalkable, middle ground; lower-right 2×2 marked ramp|

All six groups are unbuildable. The first five account for the **540** formerly out-of-range entries. A complete comparison found another **666** instances of tile 15953: its group 997 exists in classic data but is empty. That sixth substitution is enabled only when the map also contains one of the five explicit newer ramp IDs, preserving older maps that intentionally use the empty classic group.

The engine checks the complete classic CV5/VF4 fingerprints before enabling these definitions. It appends one internal tile group and six collision records to per-game state; the caller's global asset bytes remain unchanged. Raw map tile values remain intact. Original newer definitions, when supplied, take precedence. Unknown invalid tiles retain the safe tile-zero fallback. Ground-height sight queries now use the same resolver as movement, avoiding an out-of-range lookup when a unit reveals an unsupported tile.

The renderer builds six approximate graphics from 96 references to existing caller-owned 8×8 minitiles. No new pixels, modern graphics files, or original game archives are bundled. These recipes preserve recognizable ramp edges but are **not exact reproductions of the newer artwork**. The game minimap and map-selection preview use the corresponding terrain samples.

## Reference evidence

[Blizzard's 1.22.0 announcement](https://news.blizzard.com/en-us/article/21965879/starcraft-remastered-patch-1-22-0) documents the newer ramp additions. Geometry was checked against exact files retrieved from Blizzard's public free-classic CDN, build **1.23.10.13515**:

- Build config: `864772b9ff94f6d372aa4ee90ee2f8ab`.
- `TileSet/Twilight.cv5`:106444 bytes; SHA256 `1cd2ab5fb16b8065e6e6922dbe56c6edc3447900575c8b9ad1a0b1112662a10c`.
- `TileSet/Twilight.vf4`:273664 bytes; SHA256 `51342e5c022dc38a9ea653c3b3f70c2e4818b046d586a5542eec0dd771dda6c3`.

The CDN content hashes are checked against the build's encoding/root indexes. Reference metadata and retrieval provenance are in [terrain94-reference.json](../validation/terrain94-reference.json); the original reference files are excluded from the project deliverable. Modern visual references were inspected from the [bwmapgfx developer repository](https://github.com/dada78641/bwmapgfx), whose CV5 is byte-identical to the verified official file. Only classic minitile index recipes derived during comparison are shipped.

## Verification and save behavior

`tests/native_terrain94.cpp` checks every one of the 1206 placements, every associated minitile's full flags and sight height, original tile preservation, unknown-ID handling, modern-data precedence, and complete map geometry against the official reference. The first-wave entrance is reachable in the repaired map. The geometry comparison includes all 65536 tiles, not just the six special IDs.

`tests/native_ums_progress94.cpp` drives the original map using ordinary selection, movement, production, burrow, harvest and wave-button commands. It verifies that Defilers cross the repaired entrance and player units score real combat kills, plus exact save continuation and every-frame replay state equality. The run is bounded and is not a completed winning playthrough. Its checksummed pre-94 save-header fixture verifies the clear restart error without changing live state.

Older saves for this affected terrain cannot safely restore their previous tile/path-region state. The map gets a selective save-signature salt, and pre-schema 7 saves show: `This save predates this map's terrain fix; start a new match.` Unaffected classic maps keep their previous signature.

Reproduce with caller-owned original game data, the original Lurker map, and the two reference files:

```sh
python3 tests/run_terrain94.py --data /path/to/core-data \
  --lurker '/path/to/Lurker Defense SOLO 1.37.scx' \
  --reference-cv5 /path/to/modern/Twilight.cv5 \
  --reference-vf4 /path/to/modern/Twilight.vf4
```

The final frozen build passes **173296 geometry checks** and **30019 progression checks** over 30000 frames: **83 Defilers cross the entrance, 81 combat kills occur, and the wave counter advances to 13**. Exact save continuation and every-frame replay equality pass; no AI error is recorded. This simple driver is not a winning strategy and the test does not claim victory.

See [terrain94.json](../validation/terrain94.json) for source/input hashes and exact run outcomes. No physical Android device was used for these native host checks. Compatibility remains bounded to these six verified pieces; this is not blanket support for all Remastered tiles or EUD programs.
