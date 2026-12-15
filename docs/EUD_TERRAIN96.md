# EUD terrain asset reads, build 96

The pointer globals below resolve to stable virtual addresses backed by the current map's original imported tileset files. The bytes are the original file format, not host C++ structures or the renderer's synthesized fallback tiles.

| Classic pointer | File | Virtual base | Maximum bytes |
| --- | --- | --- | --- |
| `0x006D5EC8` | CV5 tile groups | `0x72000000` | 1 MiB |
| `0x00628458` | VX4 minitile references | `0x72100000` | 1 MiB |
| `0x00628444` | VR4 minitile pixels | `0x72400000` | 8 MiB |

Reads stop at the actual file length. Unknown neighboring memory remains unsupported. Legacy subtract-and-restore readers use the existing temporary read shadow; persistent writes are rejected at the trigger-pass boundary. These adapters do not implement runtime terrain-file edits.

CV5 already contributes to the original save-data identity. Schema 9 adds the actual VX4 and VR4 bytes to the EUD save identity. Rendering, pathfinding and imported files remain the source of truth; no proprietary terrain data is bundled.

The focused regression compares every exposed word against the imported files, checks exact bounds and temporary read restoration, and verifies that persistent writes cannot mutate native terrain.

```sh
python3 tests/run_eud_terrain96.py --data /path/to/classic-game-data
```

Primary address/type reference: [ScQuickLaunch Offsets.h, pinned revision](https://github.com/TheNitesWhoSay/ScQuickLaunch/blob/b392a701eb584e7cbd197efb3b178cd679688932/ScQuickLaunch/Offsets.h). The globals also appear as `gpMtxInfo`, `gfpMtxSet` and `gfpCellBuf` in Blizzard's [RECON 2018 EUD emulator presentation](https://recon.cx/2018/brussels/resources/slides/RECON-BRX-2018-Starcraft-Emulating-a-buffer-overflow-for-fun-and-profit.pdf).
