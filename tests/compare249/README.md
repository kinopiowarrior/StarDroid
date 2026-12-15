# Reproducing build 249

Use Linux, a C++17 compiler, Python 3.12, zlib, Unicorn 2.1.4, and your own game inputs. The archive omits the original PC executable, retail data files, replay collection, desktop simulator and signing configuration. The commands below run from the extracted project root.

## Controlled PC comparison

```sh
out=/external/check249
core=/external/data
exe=/external/StarCraft.exe
python3 scripts/prepare_native.py
bash tests/compare249/build.sh "$core" "$out"
"$out/checks" "$core" app/src/main/assets/native/weave.scx
mkdir -p "$out/crops"
SD_TILES="$out/crops" "$out/draw" "$core" "$out/terrain"
python3 tests/compare249/run.py --pc-exe "$exe" --core "$core" --probe "$out/field" --dat-root "$out" --geometry "$out/geometry.tsv" --jobs 4
```

Add `--track` to verify the four trajectories in the interactive report, `--suite confirm` for the original image inventory, or `--limit 3` for three examples per group. A single case can be rerun with `--case` and the quoted case string from the report, including the first number. Verification compares both trace hashes with their respective measurements. A known difference must reproduce on both sides to pass this check.

The first number is the initial number of independently updated actors, excluding attached turrets. The remaining fields are scenario, ticks, group size or test parameter, types A and B, two coordinate pairs, initial random seed, and optional order timer. Older scenario IDs retain their definitions from compare248. Each case starts in a fresh child process on Weave with strategic AI disabled.

| Group | What it checks |
| --- | --- |
| confirm | All prior live image comparisons including the four corrected groups |
| vision | Energy loss, both viewpoints, detector crossings, extended attacks and targets moving away |
| mix | Additional state and image measurements on earlier movement, economy, command interruption and spell cases |
| stress | New group sizes, lanes, target types, worker traffic, repairs, healing, morphing and loading |
| linked | The parent and the separate turret record after each tick, including sprite position and elevation |
| goal and team | Move, Attack Move and Patrol commands into occupied terrain, for individuals and groups |
| stance | The same three approaches with owners reversed, initial orders and received commands |
| volley and close | Matched sets with inactive, Hold Position and Player Guard defenders at two approach distances |

The PC harness runs the hashed 1.16.1 x86 unit and bullet routines in Unicorn. The executable receives terrain, initial units, image records and explicit input events. Neither simulator copies subsequent state from the other. The render viewer is player 0. Before tick one, pre-cloaked detected units use the original reveal routine at 0x497ED0. Extended runs initialize both 228-entry strength tables using the original setup at 0x4313C0, and restore these tables with the opening state. The additional fields include detection, secondary-order position, terrain exclusion bounds, hit miss index, strength, worker gather reference and active fade values. The linked runs also compare the sprite type, elevation and position. The runner verifies the projection of those fields and the image layers. It does not run the entire Windows application or record its display.

Each frame contributes the ordered live image list, including count, type, mirror and hidden flags, draw mode, facing, offsets, animation, wait, base and directional frame. The PC occasionally keeps a pointer to an image that has left the live list. The separate primary-image record is retained. A row qualifies as detached only if the live lists, all compared gameplay fields and the global sequence agree. Raw primary discrepancies can also occur inside other rows. Frame numbers are one-based and exclude the opening seed.

An out-of-file animation request is compared as a 16-bit script register. Every sampled native drawable must have a valid GRP frame. The script comparison makes no claim about undefined pixels. The crop test renders over real Weave terrain in the Classic renderer and compares with an independent pass using the PC ground-mark mode. The before images are from build 248. Both are native renders.

## Recheck the previous release

Compile the current field probe with `-DSD_PRE_249` against a prepared 1.9.67 tree. Use the include paths, backend and Smacker objects from that tree, with the current field.cpp supplied by absolute path. Run the same command with `--previous` and the older probe. This selects all newly divergent cases and verifies the stored build 248 results. The conventional save and recording tests are listed in BUILD-1.9.68.txt.

## Whole-replay comparison

```sh
python3 tests/compare249/replays.py --core "$core" --probe "$out/match" --replays /external/replays --jobs 4
python3 tests/compare249/verify.py /external/StarDroid-1.9.68.apk
```

Name each replay by its ID with a .rep suffix. The driver checks the input SHA-256 and both native series, including frame zero. Add `--id r3f5d3ad4a` for the canceled Refinery, or `--id r1d6ce7cbc` for a continuation. Reference hashes come from SC4J-SCR. The peer revision and channels are in validation/parity249.json. To regenerate the independent Java reference, follow the setup in tests/compare247/README.md and the pause and restart procedure in tests/compare248/README.md. A partial reference and an altered continuation are separate results.
