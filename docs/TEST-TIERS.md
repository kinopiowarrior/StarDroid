# Running StarDroid test tiers

From the developer source directory on Linux, run `python3 scripts/prepare_native.py`. The tests use Python 3, a C++17 host compiler and JDK 17. The installed-data and game UI checks also use the Android API 35 JAR. `python3 scripts/setup_toolchain161.py` installs the development tools and the JVM test dependency. Public CI uses the pinned JSON JAR directly.

```bash
python3 tests/run_tiers197.py --tiers fast --work /tmp/stardroid-tests
python3 tests/run_tiers197.py --tiers all --core /path/to/classic-data --work /tmp/stardroid-tests
```

| Tier | Exercises | Local inputs |
|---|---|---|
| `fast` | Simulation and contract drift, patch decoding, audio rules and archive fixtures | Prepared source and host tools |
| `installed` | Optional content-pack admission, native simulation, replay, UMS launches, DAT fields, AI, movement, animation scripts and campaign audio | `StarDat.mpq`, `BrooDat.mpq` and `patch_rt.mpq` in `--core` |
| `gpu` | Production GLES resource allocation, state and cleanup. With `--core`, also runs the rendering and visibility comparisons. | EGL, OpenGL, a working driver and EGL/GLES headers. `--gpu-headers` can select an alternate include directory. |
| `long` | Bounded map and replay corpus plus timed headless simulation windows | Prepared source and the same three Classic archives |

`tiers.md` and `tiers.json` are written under `--work`. Each executed check has its own log. The process exits with 1 when a check fails and 2 when a selected tier lacks a prerequisite. Unselected tiers are marked `not-run`. GitHub Actions writes the same table to the job summary. The supplied workflow runs the fast and GPU tiers on public fixtures. Run the installed and long tiers locally with your game data. Add `--community DIR` to include the pinned public recordings, or `--previous-replay FILE` for an original 1.9.15 recording. Use `--previous-build197 FILE` to add a genuine 1.9.16 recording.

Software GLES exercises the graphics code. Headless benchmarks measure host simulation time. To build the separate Android benchmark, run `python3 tests/build_android_replay_benchmark197.py --ndk /path/to/ndk --work /tmp/stardroid-android-bench`. The script prints the device commands. Use three Classic archives and a supported replay with at least 1,000 frames. A physical Android device is required for handset rendering, audio-output and performance measurements.

The comparison for 54–90 also has focused runners in `tests/`: `run_eud198.py`, `run_network198.py`, `run_replay198.py`, `run_graphics198.py`, `run_presentation198.py`, `run_updates198.py` and `run_install_smoke198.py`. Use `--help` on each for its specific inputs. The device smoke test requires a dedicated emulator. The reference replay runner accepts separate original Windows capture files.
