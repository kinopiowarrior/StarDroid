# Gameplay comparisons for build 245

Run from the extracted source root on Linux with Python 3.12, Unicorn 2.1.4, GCC/G++ 14, zlib headers and the build prerequisites. Use an empty output folder. Prepare both this source and 1.9.63 with each tree's own scripts/prepare_native.py. Keep all original game files outside the source tree.

## Controlled sequences

Put StarDat.mpq, BrooDat.mpq and patch_rt.mpq in the data folder and the two newer recordings in the replays folder under the names example.rep and broken_tags.rep. The Weave map is part of the app's existing fixtures. The expected executable SHA-256 is ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46. The loader verifies it before use.

```sh
bash tests/compare245/run.sh /external/data /external/StarCraft.exe /external/replays /external/check /external/StarDroid-1.9.63 --jobs 3
```

Use --map weave or --group mine to restrict the comparison. The runner uses an isolated child process for each arrangement. It exports terrain geometry, unit records, image state, actor ordering, spatial indexes and occupied tiles at the start. PC code then advances its own units and projectiles through every tick, without resynchronizing. The host and prior build use the same opening. When the raw host traces are identical the PC result is reused. Otherwise the PC trace is repeated and its digest must agree.

The TSV columns contain map, group and the input line. The input line gives order scenario, frame count, group size, two unit types, starting X/Y, target X/Y and random seed. A case in validation/field245.json also prefixes the number of actors. Each first difference records the tick, zero-based actor index, host byte and PC byte. See compare244/trace244.py and duel.py for field masks. Positions and targets use simulation coordinates. Health is in 1/256 points. Shared targets use actor indexes, with untracked pointers mapped to a common sentinel. Presence is checked before other fields. The global sample includes order timers, random state and player zero resources.

These comparisons use shared map geometry with controlled visibility and track the original actors. They exclude independent PC map initialization, live user input, graphics, sound, AI and complete world hashes. The separate morph program invokes the original group command and one complete unit and projectile update. Its 24 cases cover two larvae, three supply levels, four mineral amounts and both selection orders. The comparison is limited to admission, egg identity and accounting. The fixture has no parent hatchery.

## Complete recordings

The recordings in validation/games245.json are identified by repository, revision, path and digest. Either name each file by its id plus .rep, or preserve its path under a subfolder named for the repository. The native check opens and advances each recording twice. It compares the two frame streams and selection logs. The separate desktop check takes a checksum over visible units in creation order, the random state, and the mineral totals for slots 0 through 7 at each frame. The initial state is checked and excluded from the frame counts.

```sh
python3 tests/compare245/replays.py /external/check/match /external/data /external/replays /external/matches
```

For a single comparison pass --id c42ec0d8b0. For detailed unit data run match with arguments CORE REPLAY OUTPUT_PREFIX LAST_FRAME FIRST_DETAIL_FRAME. The .cross file will contain D rows from FIRST_DETAIL_FRAME onward. The .txt file contains S for select or add references, M for an unresolved reference and F for summary checkpoints. A missing reference can be an ordinary delayed selection of a dead unit. Do not equate the count with a number of separate bugs.

## Independent desktop reference

The replay and LAN runs use the public SC4J and SC4J-SCR source snapshots recorded in validation/games245.json. Supply GitHub source ZIPs with their default commit-prefixed directory names and the JetBrains annotations JAR identified by SHA-256 in desktop-inputs.json. Use JDK 25. The helper checks the source and adapter digests. It only stages copies into a fresh directory. The external peer reads the same classic archives, skips the unused decorative foliage, and runs without the Remastered observer and status panels. No gameplay or network results are injected into the other engine.

```sh
python3 tests/compare245/desktop.py /external/sc4j.zip /external/sc4j-scr.zip /external/annotations.jar /external/jdk25 /external/peer
python3 tests/compare245/replays.py /external/check/match /external/data /external/replays /external/cross --java /external/jdk25/bin/java --classpath /external/peer/classes:/external/annotations.jar
python3 tests/compare245/lan.py /external/lan /external/jdk25 /external/peer/classes /external/annotations.jar /external/data
```

The LAN tests exchange real packets between processes on IPv4 loopback. The launcher adapts the existing four-seat test to Weave and an in-bounds rally coordinate. The separate run_scr_lan_session200.py compares recorded Windows traffic. Neither the desktop replay run nor the LAN tests provide complete-match retail PC 1.16.1 validation. The analysis reports disagreements in both directions and cannot identify the correct engine by itself.
