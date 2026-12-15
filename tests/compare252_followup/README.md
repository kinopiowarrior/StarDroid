# Replay fixes and campaign tests for StarDroid 1.9.71

See the findings in [REPLAY-AND-AI-1.9.71.md](../../docs/archive/REPLAY-AND-AI-1.9.71.md). This folder adds a separate validation run. No changes to release code, saves, APKs or archived reference hashes are required.

## Check the measurements without a PC installation

Use Python 3.12 with assertions enabled. Run from the StarDroid source root. If you have the small update ZIP, merge its StarDroid-1.9.71 directory into the same version of the source first.

```sh
python tests/compare252_followup/verify.py
```

The verifier checks recorded results against the project’s old tests and recalculates totals. To generate new results, use the steps below.

## Prepare a fresh run

Use the native preparation process in BUILD-1.9.71.txt. The prepared engine must be for build 252. Use a short, writable, new output path outside the project. The examples use Bash. With PowerShell, set the variables using ordinary PowerShell syntax.

The data directory must contain your StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq, BroodWar.mpq and StarCraft.exe with those names. The test harness checks the 1.16.1 executable against the hash in the project. Use Python 3.12, Unicorn 2.1.4, Git, a GNU C++17 compiler, zlib headers and JDK 25. Use a 64-bit host with enough RAM for the large C++ translation units.

```sh
python scripts/prepare_native.py
D=tests/compare252_followup
DATA=/external/pc
B=/external/new-probe-directory
A=/external/new-ai-run
R=/external/new-replay-run
python "$D/build.py" "$DATA" "$B" --jobs 2
python "$D/run_ai.py" "$DATA" "$B" "$A"
```

The Windows probes support MinGW-w64. Use `--zlib C:/msys64/mingw64` for a prefix containing include/zlib.h and lib/libz.a. The headers in win/ are only for one-case Classic probes on Windows. They omit the HD data path and process forking. In this audit the Windows native sources were staged using Git patch application with the same text content as the build-252 source receipt. The build script expects that preparation to be complete. It compiles a private, instrumented campaign engine outside of the project and links all other probes to the regular prepared source.

## Run the simulator comparison

Use the [SC4J-SCR source at e7bbdc79](https://github.com/fogofwarlabs/sc4j-scr/tree/e7bbdc79f995dbec0dd1da5e634983cca6f2b830), its 0.1.8 mod JAR and the extracted SC4J 0.1.8 distribution. The latter contains runtime/lib and java/bin. The original engine reference in parity249.json is 6d9e0e9e64f4d339cfc6b3f1f4b966e577ff561a. Use the mod JAR with SHA-256 c68ac5f2bd10255a9ef6946f02bc47c50bca068aa8c1d46ed6b0033ef7743c20. The tested SC4J Windows ZIP has SHA-256 ce8b01080d8d6d1b3b6c20c23611de133633ce5569db9ce69f3e309db4af6c69.

Place these replays from scr-game/src/test/resources/replays in one folder. The runner checks the entire file against validation/parity249.json. Files named by ID with the .rep extension also work.

| ID | File | Source subfolder |
|---|---|---|
| r11e440bc6 | CWAL_00000188.rep | detection/cwal |
| r7a46d8dfd | CWAL_00000305.rep | detection/cwal |
| r7a310ff05 | CWAL_00000001.rep | detection/cwal |
| rfac1fd778 | CWAL_00000023.rep | native/cwal |
| r43de273cd | CWAL_00000180.rep | detection/cwal |
| r087d0866c | CWAL_00000209.rep | detection/cwal |

```sh
python "$D/replays.py" --data "$DATA" --bin "$B" --src /external/sc4j-scr --sc4j /external/SC4J-0.1.8 --jar /external/scr.jar --jdk /external/jdk-25 --replays /external/replays --out "$R"
cp "$R/replays.json" "$A/evidence/"
python "$D/verify.py" "$A/evidence"
```

The runner reads an untouched simulator checkout. It applies sc4j-last-target.patch to a private copy of ProjectilePhase.java, checks the resulting SHA-256, then compiles separate stock and patched classes. It verifies all six historic adapter edits and uses the project's existing terrain reader. In a separate SC4J-SCR checkout you can also use `git apply --check` and `git apply` with the patch file. The modified simulator file and supporting copyright notices are identified in this folder. No part of the game needs this patch at runtime.

## Read the evidence

- **replays.json** contains input digests, PC spell outcomes and native versus simulator trace pairs. The order is simulator first and native second. For the two problem files, raw uses the old metadata setting, terrain restores the terrain input and fixed also applies the projectile fix. Each trace contains setup plus one row per frame. Only line endings of textual traces are normalized. The binary detail streams are compared byte for byte.
- **openers.csv** lists the 64 campaign entries and actual durations. An early in-game outcome stops a run. A blank script list means no interpreter call was seen before that limit. Trigger activity is separate.
- **instructions.csv** counts visits grouped by script, zero-based owner, file, instruction offset, opcode and town. The argument column is the next raw byte for orientation. It can be a following opcode.
- **attack_checks.csv** records requested unit count, current assigned region, acceptance flag, candidate availability and retry gaps. A candidate is a unit that StarDroid's target search could select. Region -1 means none is assigned. The trial column marks the isolated experiment.
- **extended.csv** compares seven longer baselines and seven experiments. The attack counter is the sum of per-town internal attack counters at the end. It does not measure successful attacks or damage. The test-only SD_TRIAL_EMPTY switch is compiled into the isolated campaign observer. It has no effect in the app.
- **paired.csv** reports delays between dispatch and progression when a wait condition is removed on the next tick. For opcode 14, condition 0 means no assignment or hostile unit, 1 means accepted, and 7 through 9 give the assigned region's state. For opcodes 15 and 71 it means readiness. For 18 and 53 it is the pending region flag mask. For 99 it is a region state.
- **omega.json** records one local PC dispatch per scenario and owner at the first empty attack. The input comes from StarDroid just before tick 1808. PC memory receives the terrain graph, unit list and order/status fields used for the search, region flags, alliances and the script position. The probe sets up one instruction with an empty party and a following wait sentinel. The first case uses deterministic selection. Four more cases vary the random seed. A separate control marks everyone allied. These are isolated decisions using projected state. They do not model the later Windows region-manager ticks.

Do not distribute the extracted game data, replays or intermediate map snapshots. These tests need no network access once the external inputs are present.

## Attribution

The patch modifies ProjectilePhase.java from SC4J SC:R mod, copyright 2026 Fog of War Labs, under the Apache License 2.0. The original LICENSE and NOTICE are in sc4j/. The change records the final sprite position immediately before a projectile loses its unit reference. It is a local test dependency patch. It has not been submitted upstream.
