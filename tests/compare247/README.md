# Frame comparisons for build 247

Run commands from the project root with Bash on Linux. See BUILD-1.9.66.txt for dependencies and setup. Use Python 3.12 with assertions enabled, Unicorn 2.1.4, a C++17 compiler and zlib development headers. Use empty working directories. The source package contains measurements. The PC game, captured games, reference sources and signing material are external inputs.

## Inspect the recorded results

The first command recomputes totals from the individual rows, checks the PC and native trace hashes, and optionally checks the APK against its receipt. The second builds the offline interactive report.

```sh
python3 tests/compare247/verify.py /external/StarDroid-1.9.66.apk
python3 tests/compare247/report.py /external/report.html
```

## Controlled PC 1.16.1 checks

Use the unmodified executable with the SHA-256 in validation/sequences247.json and the five archives listed in BUILD-1.9.66.txt. Place the recordings in the replay folder as ID.rep using the IDs and SHA-256 values in validation/parity247.json. The sequence run needs example.rep and broken_tags.rep. Weave is included.

```sh
core=/external/data
exe=/external/StarCraft.exe
replays=/external/replays
out=/external/frame247
python3 scripts/prepare_native.py
bash tests/compare247/build.sh "$core" "$out"
python3 tests/compare247/sequences.py --out "$out/seq" --core "$core" --probe "$out/field" --pc-exe "$exe" --dat-root "$out" --replays "$replays" --jobs 2
"$out/field" "$core" weave "$out/terrain" <tests/compare247/targeted.txt >"$out/targets"
SD_TERRAIN="$out/terrain" STARDROID_CHECK236="$out" python3 tests/compare247/edges.py "$exe" <"$out/targets" >"$out/edges.json"
cmp validation/edges247.json "$out/edges.json"
```

The runner extends the setup and per-frame projection in tests/compare246. It loads a common initial state and terrain into the host and the emulated PC routines. The PC updates its state independently after setup. The compared unit, projectile and random-state fields are defined in compare246/pc_orders.py and compare246/field.cpp. The new cases vary seeds, durations, matchups and Recall formations. The results in seq/results.json contain one pair of trace hashes per case. The archived results include extra beforeRecall measurements from development.

The route test takes terrain from a game at setup. The PC code rebuilds the region map before comparing cells, connected components and directed links. Use each replay listed in the layouts array in validation/regions247.json.

```sh
id=broken_tags
SD_DUMP_TERRAIN="$out/grid" "$out/match" "$core" "$replays/$id.rep" "$out/setup" 0
SD_TERRAIN="$out/grid" STARDROID_CHECK236="$out" python3 tests/compare247/regions.py "$exe" >"$out/regions.json"
```

## Whole replays and actual PC samples

The full-game peer is SC4J-SCR. Its revision and the sister project revision appear in validation/parity247.json. Use the two corresponding source ZIPs, JDK 25 and the annotations JAR pinned by tests/compare245/desktop-inputs.json. The desktop build verifies the inputs. The optional terrain adapter supplies matching CV5/VF4 definitions only to the peer, based on table hashes and peerTerrainDelta. It does not consume game state. The paired reader verifies its own source list and extracts stable sample hashes from the source archive.

```sh
jdk=/external/jdk25
ann=/external/annotations.jar
peer=/external/peer
scr=/external/sc4j-scr.zip
python3 tests/compare245/desktop.py /external/sc4j.zip "$scr" "$ann" "$jdk" "$peer"
bash tests/compare247/terrain.sh "$peer" "$out/desktop" "$jdk" "$ann"
python3 tests/compare247/samples.py "$scr" "$jdk" "$ann" "$out/samples"
python3 tests/compare247/replay.py "$core" "$out" "$jdk" "$ann" "$peer" "$replays/r3f5d3ad4a.rep"
```

The last command identifies the replay by file hash, compares the nine groups every frame and checks all available samples. It saves the measured JSON even if results changed. Success means the measured differences and trace hashes match the published build. The example should show a single difference at frame 6004. To run every file with the ID naming convention, use the same variables and run the loop below.

```sh
python3 -c 'import json; print(*(r["id"] for r in json.load(open("validation/parity247.json"))["replays"]), sep="\n")' >"$out/ids"
while read -r id; do
  python3 tests/compare247/replay.py "$core" "$out" "$jdk" "$ann" "$peer" "$replays/$id.rep" || exit 1
done <"$out/ids"
"$out/checks" "$core" app/src/main/assets/native/weave.scx "$replays"/{r74b805a1f,r6b7e6cb65,r3f5d3ad4a,r05748081e}.rep
```

Each desktop trace contains a simulation checksum, random state, resources and six finer unit digests per frame. They cover identity, health, orders, movement and pathing. Digest comparison cannot detect differences outside its fields. Frame zero is separate. A short desktop prefix stays separate from complete games. The additional PC Remastered captures check resources and supply, random state and call totals, the 256 source counters and ordered visible and hidden unit lists only at stable sample frames. They do not cover every intermediate update. Game 19 has samples at 6000 and 6024. Neither establishes the type ID at 6004.

The parser scan in validation/retail-regressions247.json counts files that opened. Only rows in validation/parity247.json have a whole-game comparison or a documented partial trace. Commands needing stale or dead unit references can be ignored by the game. The reference counts in that file alone are insufficient to infer a gameplay difference.
