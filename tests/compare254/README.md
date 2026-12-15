# Campaign AI checks for build 254

## Reading the results

The tests answer three separate questions.

1. Can the mission scripts make progress? The host runner plays all 64 catalog entries on Normal and Hard with idle, attack, defense and raid inputs. It caps idle runs at 60,000 steps and active runs at 24,000. The 16 entries that previously stalled also get 120,000 steps on both difficulties with invulnerability enabled. Those 32 stress runs exercise late waves under artificial conditions. Any run can stop at a mission result.
2. Does the PC attack selector choose the same staging region, objective and next random state when supplied the same inputs? The runner exports each decision and a host-side emulator runs the PC 1.16.1 routine on those inputs. A choice with no suitable region is included. Only scripts reaching the selector contribute comparisons. A nonempty departure counts a group entering the attack phase. It does not imply arrival or victory.
3. Do two independently progressing games look the same? The nine recordings in pc/ cover seven missions. The original Windows program ran under Wine in a test guest with a display workaround. The native host game loads the same mission and receives the captured initial random seed once after setup. Later frames run independently. The comparison joins identical frame numbers and leaves gaps unpaired. No later reseeding or resynchronization occurs.

The longer script tests run the Android native simulation on a host. Their frame count is distinct from the smaller number of paired PC observations. These tests do not establish equivalent rendering, sound, input latency, entire playthroughs, or every trigger branch.

## Running the checks

To verify the delivered archive, APK hashes, library payloads, skirmish baseline and recorded counters without game files, run the following from the extracted root.

```sh
python3 tests/compare254/verify.py /external/StarDroid-1.9.73.apk
```

To simulate the missions, use a Linux machine with GCC and G++ supporting C++17, zlib headers, patch, Python 3.12 and the Unicorn Python package. Supply your own matching StarCraft.exe, StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq and BroodWar.mpq in a separate directory. The PC routine checks pin the executable hash in tests/compare236/base.py. Choose a new output directory on a volume with space for temporary worlds. The compiler uses several gigabytes of RAM.

```sh
JOBS=4 bash tests/compare254/run.sh /external/data /external/run254
```

The suite builds a temporary copy with read-only observations at dispatch and script instruction execution. The release run linked the same test entry points in one optimized host driver to share compilation. The script builds independent drivers. Temporary maps, raw world states, save files and PC binaries stay outside the release. The script reruns the native side of the opening comparisons against numeric PC traces. It does not start a new Windows session.

## Checks and limits

- The delay alarm groups adjacent retries of the same attack instruction on the same thread at 31-tick intervals. A span longer than 3,000 ticks exceeds the regular 180-second deadline plus the region scan margin. A short span alone cannot prove a correct move.
- The continuation tests save and restore each entry at step 226 on both difficulties, then add five targeted checkpoints per mode. The attack tests use the first suitable gathering checkpoint or an earlier fallback. They add step 5,091 for affected missions that reach it. Each test compares the saved bytes and up to 720 subsequent frames of AI and simulation hashes. Only the wall-clock camera focus deadline is held expired for byte comparison.
- For migration, tests/compare253/migrate.cpp loaded 16 private build 252 snapshots at their original blocked instructions. The snapshots are intentionally excluded. See tests/compare253/README.md for regeneration from an older tree.
- Skirmish uses 12 observer games on Weave, three race pairings across four difficulty levels. Every 120 frames the harness records the network hash. The 1.9.72 file is the reference.
- The objective tests kill the worker carrying the Psi Emitter during both kinds of spatial query and check that the pickup appears exactly once. The opening scan follows the IDs of computer-owned Lurkers already buried at initialization. Later movement can be intentional.
- The paired captures report the first mismatching frame and the total number of differing pairs for each field as [total, first]. A frame can differ in several fields. The timer and script head summarize a clock and a single active script. Neither describes all state.

## Included measurements

- results/runs.csv includes input, outcome and wave counts. Outcomes 0, 1 and 2 mean still running, win and loss respectively.
- results/routes.csv.gz includes the native and PC choices. results/phases.csv.gz contains attack transitions. results/waits.csv.gz stores retry spans. results/samples.csv.gz holds sparse host hashes.
- results/paired.json and the compressed numeric tables contain the matched-frame evidence. The PC tables use the suffix -pc and the native tables use -stardroid. A stored staging value of zero means no active stage. Otherwise the value is the region index plus one.
- results/cues.json contains selected events. The PC transfer of two Hatcheries was observed on frame 368 and the campaign Creep Colony count fell from 14 to 13 on frame 367. The first four deployed tanks in The Trump Card switched on frame 277. The observed PC ammunition increments for Omega are tested directly in cues.py.
- results/continuations.csv stores each restart check. A first difference of -1 means no difference during the measured window. results/migration.csv records the number of steps until each older blocked instruction advanced.
- metrics.py regenerates validation/campaign254.json from the included result tables. The release tables omit private saves and game archives.
