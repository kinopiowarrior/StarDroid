# Continuous gameplay comparison

This regression suite uses the native Android engine on Linux and the supported x86 1.16.1 executable. It compares simulated state after each unit and projectile update. A single fixture is an isolated sequence on open terrain. None of the tests boot the Windows application.

## Reproduce

Prepare the release source with Python 3.12 and a C++17 compiler on Linux. Use a fresh work directory with at least 3 GiB available. The live comparison requires Python Unicorn 2.1.4 and your own supported PC executable. The core directory must contain StarDat.mpq, BrooDat.mpq and patch_rt.mpq.

~~~sh
python3 scripts/prepare_native.py
python3 tests/run_retail244.py --only retail244 --work /tmp/check244 --core /external/data --pc-exe /external/StarCraft.exe --previous /external/StarDroid-1.9.62
~~~

Prepare 1.9.62 separately with its own scripts/prepare_native.py. Omitting --previous uses the recorded previous results. Omitting --pc-exe compares every sequence to its stored PC digest. The parent runner retains a report and per-sequence change table, then removes temporary traces and extracted data.

The executable SHA-256 is ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46. The loader checks it before executing any code. Game binaries, MPQs, raw data tables, scripts from the game and owner credentials are external inputs.

## Method

1. cases.tsv has one tab between category and the eight integer parameters. In order these are initial type, mode, frame count, start X, start Y, direction and two mode-specific parameters. Examples include a move destination, a second unit type and horizontal spacing, or a morph target. The modes are defined in tests/retail244.cpp.
2. Each native test starts in a separate child process. The fixture uses the existing unit factory and archive loader, replaces terrain with one flat 64 by 64 tile area and uses scripted unit orders. The normal unit and bullet updates run every tick. No campaign logic, AI controller, trigger script or EUD write is run. A shared unit-field reader serializes native values. For resources the active-gatherer flag comes directly from the resource, independent of the waiting worker list.
3. Only initial unit records, queued orders and animation layers go to pc.py. Both native starting records must agree. PC references are rebased, the unit lists, map index, free pools and script data are initialized, and visibility is fixed. The PC executes 0x4ED000 and 0x48C3D0 once per frame. Frame zero is excluded. The two engines retain their own state and random stream between updates.
4. trace244.py specifies compared byte ranges. These include health, shields, energy, exact and pixel positions, waypoints, speed, direction, movement and order state, phase, signals, cooldowns, production and research timers, button sets, status effects, resource amounts, repair timing, random state and order counters. Presence is checked through unit removal. Engine addresses, unused fields and allocator identities are not compared.
5. The test checks every frame for each original actor. Helpers, projectiles, split offspring and spell-created objects run in the simulation. Their effects are reflected on the tracked actors and global state, but their own fields are not individually traced. There is no comparison of rendered pixels, Android touch handling, audio, full-map vision, real-time scheduling, pathfinding on complex maps, AI choices, live multiplayer, UMS or EUD.
6. expected.json records SHA-256 digests of the selected frame fields per sequence and the previous and current counts and first differing frames. A zero first-difference value means no difference. Live mode requires the PC digest to agree with the recorded digest, then requires the current build to match PC. The previous build is separately checked when supplied.

## Test setup corrections

The initial mining comparison used a waiting worker count in place of the resource's active-gatherer flag. Spell-created units needed free slots on PC. Paired hatches use the original landing-offset data, and damage overlays need their offset tables and the shared random generator. The final comparison uses the corrected setup on all cases. These setup corrections are excluded from the gameplay fix count.

Shorter boundary probes stop at the specified limit. The test population includes artificial timer, damage, energy, status and queue combinations alongside normal sequences. The result establishes agreement for the compared values and durations only.
