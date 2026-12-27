# Build StarDroid 1.9.83

[Project](../README.md) · [Android version](../app/build.gradle) · [Release notes](CHANGES-1.9.83.md)

This source snapshot builds **1.9.83 (264)** for ARM64 and x86-64. The simulation, replay and network versions remain at 258 for compatibility.

## Build from a clean checkout

Use x86-64 Linux with Python 3.12, GNU Make, Git, patch, Perl and a C++17 compiler. Allow several gigabytes of free space and internet access for the initial tool download. You can compile without importing any StarCraft files.

Run these commands at the repository root.

```sh
python3 scripts/setup_toolchain161.py
python3 scripts/build_test264.py --build-native --jobs 2
python3 scripts/package_android_offline.py --java-home .tools/jdk-17.0.21+9 \
  --output dist/StarDroid-1.9.83-unsigned.apk
```

The setup script checks the downloads for JDK 17, Android platform 35, Build Tools 35.0.0 and NDK r27d. Use `--jobs 1` to compile one architecture at a time on low-memory machines.

The last command creates an **unsigned APK**. Sign it with your own Android key before installing it on a test device. A build signed with a different key cannot update an official installation. Use a separate device or emulator to protect your existing saves and imported data.

### Development builds with Gradle

For a locally signed APK, run the setup and native build above, then run the following commands with the signing variables unset. The build script stages the assets before it assembles the app. It needs network access on its first run.

```sh
export JAVA_HOME="$PWD/.tools/jdk-17.0.21+9"
export PATH="$JAVA_HOME/bin:$PATH"
python3 scripts/build_nearby.py --skip-engine
```

The resulting file is `dist/StarDroid-1.9.83.apk`. See [app/build.gradle](../app/build.gradle) for the optional signing variables. Keep all signing material outside this repository.

## Working on the engine

The native build prepares the pinned engine under `native-engine/` and generates three shared libraries per architecture in `native-libs/`. Edit [native](../native), the [patches](../patches), or the corresponding source in [vendor](../vendor) and [third_party](../third_party). Rebuild after native changes. To replace the separate libsmacker decoder, edit [its source](../vendor/libsmacker) and repeat the native build and packaging steps.

For a source-only check, run `python3 scripts/prepare_native.py`. This regenerates the engine without compiling the APK.

## Test minimap alerts

Use your own `StarDat.mpq`, `BrooDat.mpq`, `patch_rt.mpq` and `BroodWar.mpq` in a single directory. Run this Linux host test from the repository root.

```sh
bash tests/run_korhal_minimap.sh /path/to/data
```

The test loads Brood War Zerg mission 4 twice. The first run tries a blocked build site before placing a Spawning Pool on a valid tile. The second run goes straight to the valid site. Both runs check that construction finishes and the game keeps running. Each run also compares all 20 alert frames at nine positions, in three colors and six minimap shapes.

## Test camera zoom

Run these checks from the repository root after the toolchain setup. They use simulated input and a bounded map on the host. No imported game files are required.

```sh
python3 tests/run_normal196_zoom.py
classes=build-native/normal196-zoom/classes
.tools/jdk-17.0.21+9/bin/javac --release 8 -cp "$classes" -d "$classes" tests/CameraPanTest.java
.tools/jdk-17.0.21+9/bin/java -cp "$classes" org.openbw.androidtest.CameraPanTest
```

The [zoom tests](../validation/normal196-zoom.json) cover slow pinches, lifting and replacing a finger, mouse wheel input, zoom limits and camera movement at map edges. See [1.9.82 verification](CHANGES-1.9.82.md#verification).

## Test the supply HUD and Radio Free Zerg

Prepare the engine first and put JDK 17 on your PATH. On Linux, point both commands to a directory with `StarDat.mpq`, `BrooDat.mpq`, `patch_rt.mpq` and the original `BroodWar.mpq` containing the song.

```sh
python3 tests/run_cheats262.py /path/to/core
CXX=g++ python3 tests/run_audio197.py --data /path/to/core
```

The [cheat tests](../tests/run_cheats262.py) use temporary music imports. The [audio tests](../tests/run_audio197.py) exercise the music controls and mixer. See the [results](CHANGES-1.9.81.md#verification).

## Test all eight tilesets

Prepare the engine first. The test uses Linux with Mesa EGL, OpenGL ES 3 and libGL. Supply Classic 1.16.1 core MPQs and two local StarDroid render folders. The HD folders should each contain `main_*.anim`, `images.rel` and `hd2/tileset/`. Use the prepared Carbot view for the third argument. Each style must have its own tile files. The tests keep game data outside the source tree.

```sh
python3 tests/run_scenery261.py /path/to/core /path/to/hd2-unit-sprites /path/to/carbot-render141 --jobs 2
```

Add `--pc /path/to/StarCraft.exe` to check all stock scenery footprints against the original 1.16.1 exploration routine. This requires `pefile` and `unicorn`. Add `--switches` to change graphics while looking at the fog edge. Add `--heat` to sample 30 animation frames on every Ashworld heat tile in both HD styles.

See the [1.9.80 test results](../validation/scenery261.json). The renderer tests run on Linux and use Mesa software rendering to execute the OpenGL ES shaders.

## Check scenery at the fog edge

Prepare the engine first. On Linux with Mesa EGL, OpenGL ES 3, libGL and a C++17 compiler, use your own directory containing `StarDat.mpq`, `BrooDat.mpq` and `patch_rt.mpq`. The test builds an Ice map in a temporary folder.

```sh
python3 tests/run_scenery260.py /path/to/core
```

The optional PC comparison uses the Python packages `pefile` and `unicorn`. It checks the executable’s SHA-256 before running the isolated scenery decision against synthetic tile masks.

```sh
python3 tests/compare_scenery260.py /path/to/StarCraft.exe
```

[Scenery test results](../validation/scenery260.json) cover Android build 260. The tests use a desktop renderer.

## Check the 1.9.78 debris fix

Install development headers for Mesa EGL and OpenGL ES 3, then run the following tests. They generate their own terrain textures.

```sh
python3 tests/run_foliage209.py
python3 tests/run_debris259.py
```

See the [recorded results](../validation/debris259.json) for the 1.9.77 comparison.

Some older test suites need separate inputs. The checkout omits compressed PC comparison tables and generated import and RAR archives. See the [import fixture instructions](../tests/fixtures/content128/README.md) and [RAR fixture manifest](../tests/fixtures/rar128/manifest.json).

## Verify a release

The [Android build record](../validation/android-default264.json) lists source and APK payload hashes. The [native build record](../validation/android-native264.json) covers the prepared engine and all six libraries. The build scripts refresh local records, so keep the committed copies for comparison. Native binaries can embed the absolute source directory in assertion messages.

The [release downloads](https://github.com/kinopiowarrior/StarDroid/releases) include the signed APK, source ZIP and SHA-256 checksums. See the [archive](archive/README.md) for older build notes.
