# Original PC save feasibility

Build 198 can inventory an original format 109, version 4 PC save. The app continues to load and write its own save format. A production PC import or export is a **no-go** until the simulation state below can be reconstructed and independently continued.

Run `python3 tools/inspect_pc_save198.py path/to/game.snx`. The same command accepts multiple saves, including multiplayer .mlx saves. It reads files without modifying a game. The public inputs are the four INTERNAL saves under `scr-game/src/test/resources/saves` in [sc4j-scr](https://github.com/fogofwarlabs/sc4j-scr/tree/e7bbdc79f995dbec0dd1da5e634983cca6f2b830/scr-game/src/test/resources/saves).

| PC input | Saved frame | Map tiles | Units | Sprites | Bullets |
|---|---:|---:|---:|---:|---:|
| INTERNAL_00000001.snx | 2,405 | 128 × 128 | 1,582 | 1,617 | 6 |
| INTERNAL_00000002.mlx | 1,564 | 128 × 128 | 141 | 224 | 0 |
| INTERNAL_00000003.mlx | 3,402 | 128 × 128 | 90 | 141 | 10 |
| INTERNAL_00000004.snx | 1,267 | 128 × 128 | 70 | 114 | 3 |

All four banners identify Windows StarCraft 1.23.10.13515. The inspector verifies the file mark, inner format and version, decoded sizes and CRCs, trailer bounds, configured pool limits and serialized slot identities through the bullet pool. Each inventory in `validation/replay198.json` identifies its input by SHA-256. This probe supports raw and zlib chunks in these files. Other compression variants require their own fixtures.

| PC state | Corresponding StarDroid state | Result and outstanding work |
|---|---|---|
| Banner, version, information, 12 player records, local record slot, map dimensions, frame and RNG | Header, player roster, dimensions, simulation frame and LCG state | Read from all four files. Restoring elapsed time and randomness also requires the associated timers and per-source counts. |
| LMTS and object pools | OpenBW object containers, allocation limits, generation-bearing identifiers and free lists | Measured image, sprite, thingy, flingy, unit and bullet counts. Two-pass allocation must translate PC indices into stable engine IDs and reconstruct free-list order. |
| Active unit records, target links, transport occupants, image chains, queued orders and bullets | Unit union, unit ID, orders, sprites, images and bullets in the native save codec | The inventory validates distinct indices. Restoring links requires translating the correct union arm, null sentinels and active lists; copying pointer-width fields cannot establish identity. |
| Terrain overlays, map arrays, path records and region lists | Tiles, pathing structures, terrain changes and unit path state | Trailer fields and dimensions available. Current movement/region state needs reconstruction against the correct map and data files. |
| AI computer section | StarDroid campaign/skirmish AI towns, builds, requests, regions and script threads | Similar fields, different runtime models. Verify script identity, instruction position, wake time and queued work using genuine saves with active AI. |
| Triggers, selections, game settings, elapsed time | OpenBW running triggers, waits, switch/death data, player selections and host policy | Restore continuation indices and owner order. Compare load during a pending Wait against the next observed retail frames. |
| Extension blocks and EUD | StarDroid emulated memory, object references, input and host state | Arbitrary EUD and runtime addresses are unsupported. Bound object-backed references and establish pointer provenance before admitting a specific profile. |
| Skin and sprite-owner footer, screen position, foliage and strings | Renderer assets, viewport, map string tables and presentation state | Tag inventory available. Separate required gameplay fields from optional appearance; report unknown fields before committing any restored world. |
| Writing a Windows save | Dedicated PC encoder, validation against a supported PC installation | No PC writer. A loadable header is insufficient. Require the original game to load, resave and continue with the same data. |

### Revised estimates

Ranges are engineering estimates for one engineer familiar with the two engines, assuming matching legal game data, original Windows reload access and representative saves with frame observations. They exclude UI localization and unrelated simulation fixes.

| Milestone | Incremental effort | Go criterion |
|---|---:|---|
| Read-only pool, link and world-section mapping | 1–2 engineer-weeks | Consume every byte of four fixtures, identify all referenced slots and explain remaining fields. |
| Single-player melee import and deterministic continuation | 3–6 additional engineer-weeks | Compare at least 1,000 frames including active orders, combat and RNG; rejected imports leave the current game intact. |
| UMS triggers and campaign AI import | 4–8 additional engineer-weeks | Original saves cover active Waits, AI scripts, production, deaths and restored region state. |
| PC export of the admitted non-EUD profile | 4–8 additional engineer-weeks | Original Windows load/resave succeeds and repeated continuation agrees. |
| Multiplayer resume and general EUD | Separate estimate | Requires peer-wide resume semantics, EUD memory mapping and corresponding original inputs. |

The first two milestones put a constrained import at 4–8 engineer-weeks. Wider non-EUD import and export together total 12–24 engineer-weeks on those assumptions.
