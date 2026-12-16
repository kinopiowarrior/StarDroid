# Build StarDroid 1.9.79

[Project](../README.md) · [Android version](../app/build.gradle) · [Release notes](CHANGES-1.9.79.md)

The Android project on `main` builds **1.9.79 (260)** for ARM64 and x86-64. The scenery fix changes rendering only. The simulation, replay and network versions remain at 258 for compatibility.

## Build from a clean checkout

Use x86-64 Linux with Python 3.12, GNU Make, Git, patch, Perl and a C++17 compiler. Allow several gigabytes of free space and internet access for the initial tool download. You can compile without importing any StarCraft files.

Run these commands at the repository root.

```sh
python3 scripts/setup_toolchain161.py
python3 scripts/build_test260.py --build-native --jobs 2
python3 scripts/package_android_offline.py --java-home .tools/jdk-17.0.21+9 \
  --output dist/StarDroid-1.9.79-unsigned.apk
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

The resulting file is `dist/StarDroid-1.9.79.apk`. See [app/build.gradle](../app/build.gradle) for the optional signing variables. Keep all signing material outside this repository.

## Working on the engine

The native build prepares the pinned engine under `native-engine/` and generates three shared libraries per architecture in `native-libs/`. Edit [native](../native), the [patches](../patches), or the corresponding source in [vendor](../vendor) and [third_party](../third_party). Rebuild after native changes. To replace the separate libsmacker decoder, edit [its source](../vendor/libsmacker) and repeat the native build and packaging steps.

For a source-only check, run `python3 scripts/prepare_native.py`. This regenerates the engine without compiling the APK.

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

The [Android build record](../validation/android-default260.json) lists source and APK payload hashes. The [native build record](../validation/android-native260.json) covers the prepared engine and all six libraries. The build scripts refresh local records, so keep the committed copies for comparison. Native binaries can embed the absolute source directory in assertion messages.

The [release downloads](https://github.com/kinopiowarrior/StarDroid/releases) include the signed APK, source ZIP and SHA-256 checksums. See the [archive](archive/README.md) for older build notes.
