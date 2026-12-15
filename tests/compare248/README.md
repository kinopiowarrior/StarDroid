# Measuring build 248

The original executable, data archives, replays, desktop sources and signing files are supplied separately. Use Linux, Python 3.12, Unicorn 2.1.4, a C++17 compiler, zlib and the game data described in BUILD-1.9.67.txt. Run these commands at the source root. Use a fresh working folder.

## 1.16.1 controlled sequences

```sh
out=/external/check248
core=/external/data
exe=/external/StarCraft.exe
reps=/external/replays
python3 scripts/prepare_native.py
bash tests/compare248/build.sh "$core" "$out"
"$out/checks" "$core" app/src/main/assets/native/weave.scx
STARDROID_CHECK236="$out" python3 tests/compare248/sight.py "$exe"
python3 tests/compare248/run.py --core "$core" --pc-exe "$exe" --probe "$out/field" --dat-root "$out" --geometry "$out/geometry.tsv" --replays "$reps" --jobs 3
```

The previous suite needs the example.rep and broken_tags.rep inputs from compare245. Use --suite grid for Weave alone. Other suites are commands, interruptions, damage, hangar, timing, previous, visualPC, effectsPC and deepPC. Use --limit 3 for a smoke test of each suite. The runner checks both hashes for each row, including the known differences in extended tests.

Validation data lives in validation/frames248.json and validation/layers248.json. Case fields are actor count, scenario, duration, group size, A, B, start X and Y, goal X and Y, RNG seed and an optional initial timer. The native field driver takes the same string without the actor count. Each side starts from the same game state. No measurements from later frames are used to correct either simulation. Some tests directly set an initial order, remaining HP or timer. Scripted commands and damage events occur at the specified ticks on both sides. See field.cpp and pc.py for the schedules.

The core harness loads the caller's unmodified executable into Unicorn. It performs unit and projectile updates. It omits drawing, sound, AI strategy and networking. The main projection is defined in compare244/trace244.py, with target fields in pc.py. The PC routine at 0x42fee0 initializes the spatial search footprint before taking the starting snapshot. The hangar and timing profiles also inspect production state. The timing profile reads the circular queue in logical order.

The extended pass reads two queued orders, the primary image, and each unit sprite's linked image list. For these tests geometry.cpp extracts real frame counts and offset tables. Empty image references and released objects are handled separately. Each image row ends with a main-image bit. The live hash excludes just this bit and preserves linked-list order. A difference involving a detached PC main pointer can coexist with a matching live list. The first mismatch records are tick, zero-based actor, native and PC. The class field groups by the first observed difference. The differences in these tests are retained in the validation data.

## Classic draw comparison

```sh
mkdir -p "$out/rgb"
"$out/draw" "$core" "$out/terrain"
SD_TILES="$out/rgb" "$out/draw" "$core" "$out/terrain"
```

The first command compares indexed pixels over a patterned background. The second uses Weave and writes paired 64 × 48 RGB crops. Both passes use the native Classic renderer. A second draw temporarily substitutes the PC's detected-burrow draw mode. No PC screenshot is assumed. The attachment in the report shows the two modes at frame 98.

## Whole replays

The original comparison is against SC4J-SCR using the revision in validation/parity248.json. Use compare247/README.md to prepare the peer, terrain inputs and Java drivers. The reference here uses the same nine per-frame channels and a separate setup sample. Native traces in build 248 were recomputed and compared with the saved desktop trace hashes. The reference hashes for the first 119 games also appear in validation/parity247.json. A changed digest was investigated with the raw traces. Replay IDs are the letter r followed by nine hexadecimal digits from the SHA-256 checksum. Input file paths may be renamed freely.

```sh
python3 tests/compare248/replay.py "$core" "$out/match" "$reps/r3f5d3ad4a.rep"
python3 tests/compare248/replay.py --extended "$core" "$out/match" "$reps/r1d6ce7cbc.rep"
```

The verifier compares the native streams with the recorded native hashes. The ref field holds the desktop hashes in the same order. The ordinary run includes the setup sample in the hash and excludes it from frame counts. To recreate a desktop reference use the same ReplayCross driver as compare247, with SD_EXTRA_TRACE set to an output file, the requested total duration and SD_TERRAIN_TABLES set to the desktop delta folder for rows with peerTerrainDelta.

### Optional continuations

The ten stopped recordings have separate diagnostic results under continued. An isolated Java class suppresses Pause and Restart from the original stopping frame onward. It leaves other action dispatch and the standard peer unchanged. Some games finished after suppressing a single kind of control at the original frame. The measured desktop prefix must equal both unmodified reference hashes. The suffix is a conditional result and is excluded from the original totals.

```sh
alt="$out/continuation"
python3 tests/compare248/continuation.py /external/ReplayCommandExecutor.java "$alt"
cp_peer="$out/desktop:$peer/classes:$ann"
"$jdk/bin/javac" -proc:none -cp "$cp_peer" -d "$alt" "$alt/ReplayCommandExecutor.java"
SD_TERRAIN_TABLES="$out/desktop/delta" SD_EXTRA_TRACE="$out/ref.deep" "$jdk/bin/java" -Daudit.frame=14988 -cp "$alt:$cp_peer" ReplayCross "$core" "$reps/r1d6ce7cbc.rep" 34408 >"$out/ref.cross"
```

The supplied continuation records include the stop frame, original trigger opcode, total duration and measured prefix plus suffix. Each detail frame is 48 bytes. Each main frame is one line. Include frame zero when splitting the reference at the original stop.
