# Verify StarDroid 1.9.70

## Inspect the release offline

Run from the extracted source directory with Python 3.12 and assertions enabled. These two commands only need the standard library, the source archive contents and the distributed APK.

```sh
python3 tests/compare251/verify.py /external/StarDroid-1.9.70.apk
python3 tests/compare251/report.py validation /external/StarDroid-1.9.70-audit.html
```

The verifier checks the APK digest, all six libraries, signing and alignment records, the measurement archive, the original 1.9.69 tests, frame counts, old and new comparison hashes, replay streams and 66 sets of samples. A locally signed APK will have a different digest. The HTML opens offline and includes 13 frame histories.

## Reproduce the tests with original inputs

Use Linux, Python 3.12 with Unicorn 2.1.4, GNU C++17, zlib development headers, GNU make, patch, JDK 17 for protocol tests and org.json 20240303. These separate inputs stay outside the source package.

- Extract the 1.9.69 source in a second directory to provide the previous engine and its real schema 64 writer.
- Supply StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq and BroodWar.mpq. Supply the PC 1.16.1 executable whose SHA-256 appears in validation/layers249.json.
- Supply the 422 files named by replay ID with a .rep extension from validation/parity249.json. The terrain and seek tests also use r3f5d3ad4a.rep.
- Supply the 66 TSV files identified by captureName and sampleSchedule in validation/parity247.json. The optional export below uses the matching external desktop archive, reader JDK and annotations JAR documented in tests/compare247. The reader verifies the source files and the annotations library before compilation.

```sh
python3 tests/compare247/samples.py /external/desktop.zip /external/reader-jdk /external/annotations.jar /external/samples
```

Choose fresh probe and result directories. Set JOBS to fit the available memory.

```sh
data=/external/data
pc=/external/StarCraft.exe
previous=/external/StarDroid-1.9.69
bin=/external/probes251
out=/external/results251
reps=/external/replays
apk=/external/StarDroid-1.9.70.apk
python3 scripts/prepare_native.py
(cd "$previous" && python3 scripts/prepare_native.py)
bash tests/compare251/build.sh "$data" "$bin" "$previous"
JOBS=4 bash tests/compare251/run_all.sh "$data" "$pc" "$reps" "$bin" "$out" "$apk" /external/samples /external/json-20240303.jar
```

For a quicker check after building the probes, generate an old save and load it in the new engine. The last command repeats the native traces against the saved observations. It does not execute the PC routines again.

```sh
mkdir -p /external/quick251
map=app/src/main/assets/native/weave.scx
"$bin/legacy" "$data" "$map" /external/quick251/save
"$bin/checks251" "$data" "$map" /external/quick251/save
JOBS=3 python3 tests/compare251/native_recheck.py "$data" "$bin" "$reps/r3f5d3ad4a.rep" validation/observations251.json.gz
```

Optionally install Python Playwright and use Chromium to check the interactive report at 320, 360 and 1220 pixels.

```sh
CHROME_BIN=/external/chrome python3 tests/compare251/check_report.py /external/StarDroid-1.9.70-audit.html
```

## Reading the evidence

- The controlled cases run selected PC 1.16.1 routines under Unicorn on initialized positions and commands. The comparison includes unit records, raw queue positions, path data, live image chains, primary image identity, effect sprites, projectile updates and spell outcomes. Each case counts once even when several fields differ.
- The PC observer reads its own sprite and layer records even when the native sprite has disappeared. The broader effect pass changed the contents of retired primary slots in 356 historical cases. The previous and current engines were both tested against the expanded PC observer. Starting state, active layers and path references remained stable.
- One Valkyrie case exhausted the small test pool. The report uses the original game capacity for the affected set of 318 cases. The archive preserves the small-pool discrepancy and checks that the native trace was identical.
- Twelve deliberately invalid direct calls after sprite removal reached an unmapped PC read. They are excluded from the parity count. The Android engine matched its no-call control in every case. Separate shield tests cover a removed Probe and a live control.
- The original SC4J-SCR references are in validation/parity249.json. Two replay streams differ. The wrapper requires exactly the observed pair of hashes for each named difference, validates the other 420 files and checks partial continuations. The separate events.py test compares the first differences with PC spell calls using the observed coordinates and stationary controls. It cannot verify the remainder of those two matches on Windows.
- The 66 separate Remastered recordings exercise four groups of fields at stable sample times. Initial setup is counted separately. Neither divergent replay has a recording in this set. The host protocol tests use local peers and sockets.
