# Protected terrain overlays, build 92

The scmscx sample [WWI Trench Warfare v4.6](https://scmscx.com/map/tHVH7c48) failed before launch with `too many regions (nooks and crannies)`. Its CHK has three MTXM copies: 131,072, 32,019 and 2,413 bytes. The loader previously generated path regions after each copy, before the protected map's later terrain overlays had finished. It could reject intermediate terrain before the final overlays were read.

`patches/native-ums-regions92.patch` generates path regions once, immediately after all MTXM copies have been read and before doodads/units are created. This follows the [author-tested MTXM reference](https://docs.scmjs.dev/chk/mtxm/): each copy overwrites a byte prefix of the same fixed-size terrain buffer. Short and odd-byte overlays preserve the previous suffix. The [protected-map reference](https://docs.scmjs.dev/chk/protected-maps/) explains why intermediate copies can contain junk.

The map now loads with 1,877 regions. No allocation limit, region index encoding, pathfinding algorithm or safety check is relaxed. The engine still reserves 5,000 regions, with special/unmapped tile markers below 0x2000 and split-region indices starting at 0x2000. The same representation and allocation bound appear in [BWRegionGen by BWAPI's author](https://gist.github.com/heinermann/de2a375f27b39ffda114db050cfc77ce). This patch does not claim a new limit for every retail/remastered version.

Tests compare complete terrain/path graphs for repeated full overlays, short/odd/empty overlays, an unusable intermediate checkerboard overwritten by valid flat terrain, and the real protected map versus a single equivalent merged MTXM. They compare tile IDs, region membership/geometry, neighboring regions, split regions and contours, with pointer/index checks. The existing CHK regression suite is retained. The integration harness keeps all human slots occupied by idle peers to avoid the map's legitimate immediate no-opponent victory, then checks bounded advancement and save continuation. This is not a full playthrough.

```sh
python3 tests/run_ums_regions92.py --data /path/to/core-mpqs --map /path/to/WWI_Trench_Warfare_v_4.6.scx
```

`--engine-dir` accepts an isolated prepared engine. `validation/ums-regions92.json` records input/executable hashes and outputs. Caller map and game archives are read-only.
