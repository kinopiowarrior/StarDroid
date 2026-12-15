# Verify build 252

## Check the distributed files offline

Run from the extracted source root with Python 3.12 and the signed APK. Both commands use the standard library. The verifier checks every APK payload entry and all six native libraries. It recomputes the comparison totals from the archived observations, matches the replay results to 1.9.70 and checks the certificate and alignment records. A package signed with another key will have a different digest.

```sh
python3 -B -S tests/compare252/verify.py /external/StarDroid-1.9.71.apk
python3 -B -S tests/compare252/report.py validation /external/StarDroid-1.9.71-audit.html
```

For independent signature and alignment checks with Android build tools, run the following commands.

```sh
apksigner verify --verbose --print-certs /external/StarDroid-1.9.71.apk
zipalign -c -P 16 4 /external/StarDroid-1.9.71.apk
```

The optional report test uses Playwright with Chromium. Set CHROME_BIN to an existing executable if needed. It checks the layout and all case labels at three widths and plays the two embedded WAVs offline.

```sh
python3 tests/compare252/check_report.py /external/StarDroid-1.9.71-audit.html
```

## Rerun the experiments

Use Linux, GCC with C++17 and ASan/UBSan, Python 3.12, Unicorn 2.1.4, zlib headers, GNU patch, FFmpeg with libvorbis, EGL and Mesa with a desktop GL library exporting the GLES functions. The runner uses the installed NDK r27d headers when available. Otherwise use system EGL and GLES3 headers. The reference graphics run used Mesa 25.0.7 with llvmpipe. A different driver may produce different rounding, especially in the previous build. Leak detection is disabled for the sanitizer run.

Provide your own 1.9.70 source and data. The data directory contains StarDat.mpq, BrooDat.mpq and patch_rt.mpq with this capitalization. The PC executable must match the SHA-256 in validation/layers249.json. The replay directory contains the 422 files identified in validation/parity249.json, named by ID with a .rep extension. The output directory must be new.

```sh
prior=/external/StarDroid-1.9.70
out=/external/results252
python3 scripts/prepare_native.py
(cd "$prior" && python3 scripts/prepare_native.py)
JOBS=3 bash tests/compare252/run.sh /external/data /external/StarCraft.exe /external/replays "$prior" "$out"
python3 tests/compare252/verify.py /external/StarDroid-1.9.71.apk "$out/validation"
```

The runner uses the 1.9.70 probes for the PC observer, initialized from real map and game data. The new cases supply ordinary orders and small controlled starting states. The two engines advance independently. Both compiled builds must reproduce the same PC and native records. The checks cover the fields collected by the observer. See tests/compare251/README.md for the original comparison methodology.

The renderer run compares CPU and GLES output plus a repeated CPU frame on the same tick. The two prior forced edge cases and the prior mixer assertions intentionally fail. The collector checks the specific old outcomes and requires a clean current run. The HD runner records raw channel differences even when an earlier tolerance would have accepted them.

The audio bank probe uses all available sound table paths and a generated UMS map. The Ogg fixtures and the two example WAVs use synthetic tones. The report includes only the tone output, numerical observations and case inputs. Original commercial assets, the PC executable, the external replay collection and signing keys are separate.
