# Gameplay comparisons for build 246

Run from the extracted project on Linux. The reference environment used GCC 14, Python 3.12, Unicorn 2.1.4, zlib headers and JDK 25 for the independent Java peer. Prepare this source and 1.9.64 separately with each project's `python3 scripts/prepare_native.py`. Use clean output directories and keep your game installation outside the source tree.

## Original PC routines

Supply StarDat.mpq, BrooDat.mpq and patch_rt.mpq in the data folder. Use the original 1.16.1 executable with SHA-256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. The replay folder must contain example.rep, broken_tags.rep and c5e83f90aa.rep for the controlled checks. The IDs, hashes and origins of all recordings are in validation/games246.json.

```sh
bash tests/compare246/run.sh /external/data /external/StarCraft.exe /external/replays /external/check /external/StarDroid-1.9.64 --jobs 2
```

The driver builds separate probes from both trees. It runs compare245/series.tsv with the new executable pair and then compare246/commands.tsv. Each row specifies map, group and an input line. The line gives test kind, frame count, group size, two type IDs, starting coordinates, destination or variant parameters, and random seed. Only a group of size one implies a single primary actor. Some groups also include opponents, resources or transports.

The host exports the initial state, spatial index, terrain, occupied tiles, images, order and linked turrets. The other side executes the original PC unit and projectile routines using those inputs. No subsequent state is copied between implementations. Selected unit fields, random state and processing counters are checked each frame. Both probes must agree on the starting fixture. PC results are reused for byte-identical host runs. When a host trace differs the PC result is repeated and must retain its hash. The field manifest includes prior and current hashes, first differences and counts.

The 511 additional cases contain 256 starting directions for a neutral animal, 121 mine encounters, 90 burrow sequences and 44 morphs. Each of the 256 directions uses a seed for the first direction draw on the Polypoid fixture. Kinds 50 through 54 exercise repeated or single Unburrow using the PC order handler at fixed times. Kinds 57 and 58 start a Zerg morph without and with Muscular Augments. Their variant parameter selects normal stats, damage, delayed processing or Ensnare. Group tests also include three and ten simultaneous morphs.

The allocator probe compares 27 values in 460 cases. The four free-slot conditions cover a fresh slot, previous movement, a matching destination and leftover flight flags that lack the active bit. The two mine windows each start one frame before an explosion on Fighting Spirit. The isolated native run disables other actor updates and clears existing projectiles. The PC run receives just the mine and target plus the terrain. Only those isolated outcomes are compared directly. A separate full native step shows how the result changes in the actual match. The pre-step count of projectiles explicitly targeting the mine does not capture splash or new attacks during that step.

The simulation does not boot a complete PC game. It relies on host terrain preparation and shared starting states. It does not test every memory field, video, sound, the touch interface or Android device performance.

## Full matches

Supply all 17 recordings and match their SHA-256 values in validation/games246.json. Use the ID plus .rep, or preserve the original file path below a directory named for the source repository. Use the pinned SC4J and SC4J-SCR source ZIPs and annotations JAR described in tests/compare245/desktop-inputs.json. The helper verifies those inputs and stages a desktop comparison using the same classic game archives. It disables display-only panels and decorative foliage. Compile the current trace driver after staging.

```sh
python3 tests/compare245/desktop.py /external/sc4j.zip /external/sc4j-scr.zip /external/annotations.jar /external/jdk25 /external/peer
/external/jdk25/bin/javac -cp /external/peer/classes:/external/annotations.jar -d /external/peer/classes tests/compare246/ReplayCross.java
python3 tests/compare246/replays.py /external/check/match /external/data /external/replays /external/matches --java /external/jdk25/bin/java --classpath /external/peer/classes:/external/annotations.jar
python3 tests/compare246/depth.py /external/matches /external/depth246.json
cmp validation/depth246.json /external/depth246.json
```

Omit the Java options to check the recorded native digests alone. Use `--id c5e83f90aa` to limit replays.py to one match. The aggregate depth check requires all 17. Each native run writes a simulation fingerprint, a log of selection references, a text trace and six binary checks per frame. Two native runs must match. The text trace has a visible unit checksum, random state and eight mineral totals. The additional hashes cover gas and five groups of visible unit fields. The expanded format uses its replay slot numbering on both sides. Each .deep record consists of six big-endian unsigned 64-bit hashes. Each hash begins at the FNV-1a offset basis, then XORs and multiplies once per unsigned 32-bit value. The two trace drivers specify the field order. Frame zero is checked separately and excluded from counts.

Run the match executable with CORE REPLAY PREFIX LAST_FRAME FIRST_DETAIL_FRAME and optionally a comma-separated list of one-based replay slots for detailed D rows in the .cross file. The optional environment variable SD_EXTRA_TRACE sets the path for the binary groups. S and M rows in the .txt file identify recorded selection references and unresolved references. Delayed selections can arrive after a death. A reference count does not count distinct defects.

## Networking

```sh
python3 tests/compare245/lan.py /external/lan /external/jdk25 /external/peer/classes /external/annotations.jar /external/data
python3 tests/run_scr_lan_session200.py --references /external/sc4j-scr --java-home /external/jdk25 --report /external/packets.json
```

The first test exchanges real IPv4 loopback packets between a native guest and the independent desktop host on Weave. The second replays recorded Windows provider and synchronization inputs. Both use the Remastered network profile. Neither measures a physical phone or a live 1.16.1 Windows installation.

## Direct Polypoid follow-up

The last part of run.sh exports the full native trace for slot 1646. A second pass records how many visible units precede it just before each 150-frame timer redistribution. The PC probe uses the animal at (960, 3344) with initial facing 8, invincibility and a random seed of 159. This draw gives direction 174 and an initial order toward (931, 3357). Two updates establish the comparison at replay setup. The match then runs for 10,247 more updates without any contact between the two simulations.

The JSON records all 30 PC values as a table of unique states and an index per frame, including setup. The native replay has its own order processing timer series. Every other value must agree for the test to pass. The separate roster calculation explains the timer difference after the fact. It does not edit the emulated PC state. The first difference occurs when the visible list rank changes from 96 to 98 at the frame 458 reset.
