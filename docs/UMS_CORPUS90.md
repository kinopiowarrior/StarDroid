# UMS corpus expansion for build 90

Build 89 recorded **13 external maps**: 12 classic scenarios and one deliberately unsupported EUD rejection fixture. This pass adds **42 distinct archived maps** with no SHA-256 overlap with that corpus. Twenty-four were downloaded during this pass; eighteen were recovered from the previous working corpus and verified against their pinned Git blob hashes. The combined historical external corpus is 55 maps; current build results must be read separately from build 89 results.

The 42 added maps contain 10,823 trigger records. Actual CHK inspection found custom unit names in 35 maps, vision-off AI scripts in 19, preserved Display Text in 23, and preplaced Carriers/Gantrithor in seven. These are feature-presence counts, not completed gameplay tests. Their active trigger payloads cover 46 action IDs and 15 condition IDs.

Production Java map parsing, unchanged MPQ import, duplicate import handling and temporary-file cleanup passed **462 checks across all 42 maps**. All original archive bytes, including custom sounds, were preserved. See [import results](../validation/ums-corpus-import90.json) and [feature inventory](../validation/ums-corpus-features90.json).

Final build 90 native validation passed for **40 runnable scenarios**, plus **two explicit unsupported-extension rejection checks**. In the single-human setup, 25 scenarios advanced 6,000 frames and 15 reached a scripted outcome. Four of the latter ended immediately because other human slots were empty; all four then advanced 6,000 frames with their human slots occupied by idle peers. Save continuation was checked in 35 single-human sessions and all four idle-peer reruns. Both reports captured unchanged native inputs throughout execution and the same rebuilt executable hash. See [native corpus results](../validation/ums-corpus-native90.json) and [idle-peer results](../validation/ums-corpus-idle-humans90.json). These are bounded tests, not full map playthroughs.

All files come from [un1maginative/bwmapdb](https://github.com/un1maginative/bwmapdb) at revision `5d841cbea3b5d3907ccccad10dbb4520984bc974`. The source manifest records exact paths, original archive SHA-256 hashes and Git blob hashes. Authors/edits are retained in each original map; the feature report captures embedded credit strings where present. Repository authorship is not substituted for individual map authorship. Redistribution permission for these archive variants is not established, so their bytes are excluded from the APK and source distribution.

| Map archive | Custom names | Vision off actions | Preserved text actions | Placed Carriers |
|---|---:|---:|---:|---:|
| `BuildingUnitStack.scx` | 5 | 2 | 1 | 0 |
| `GroundUnitsStackTest.scx` | 1 | 0 | 0 | 0 |
| `StackedUnitsAndOtherTests.scx` | 3 | 1 | 0 | 0 |
| `trigger order tester.scm` | 0 | 0 | 0 | 0 |
| `Health Triggers.scm` | 3 | 0 | 6 | 0 |
| `RandomizeUnitsPlayers.scm` | 0 | 0 | 0 | 0 |
| `Detect Units Dieing.scm` | 0 | 0 | 0 | 0 |
| `door test.scm` | 0 | 0 | 0 | 0 |
| `Invisible Bunkers.scm` | 5 | 0 | 0 | 0 |
| `Binary Calculator v1.0.scx` | 36 | 0 | 6 | 2 |
| `RemoveCreep.scx` | 0 | 0 | 0 | 0 |
| `Stacked Cannon Defense.scm` | 39 | 17 | 5 | 0 |
| `Turret Defense with STACK.scm` | 62 | 6 | 11 | 0 |
| `Another Defense Stackv6.1.scx` | 7 | 6 | 2 | 0 |
| `OMFG The Carriers V231.scx` | 73 | 0 | 0 | 0 |
| `mecaVScarrier1.scx` | 0 | 0 | 0 | 12 |
| `Interceptor Dodge.scx` | 0 | 0 | 0 | 8 |
| `Talking Battleship FINAL.scx` | 43 | 0 | 10 | 0 |
| `BlackJack.scx` | 14 | 6 | 26 | 0 |
| `Final Fantasy 7 v3.0.scx` | 93 | 0 | 0 | 0 |
| `Desert Strike v0,996.scx` | 117 | 14 | 81 | 0 |
| `Freeze Tag CPU IT.scm` | 6 | 0 | 0 | 0 |
| `Minesweeper v1.7.scx` | 64 | 0 | 0 | 0 |
| `Five Triggers.scx` | 8 | 0 | 0 | 0 |
| `Lights-ONOFF v2.0! NEW.scm` | 125 | 8 | 19 | 0 |
| `Stacked Cannon Defense 3.scm` | 39 | 17 | 5 | 0 |
| `Turret D Stack Pro 2.78.scx` | 64 | 6 | 11 | 0 |
| `Carrier Defense 6-WAY V5.SCX` | 54 | 0 | 0 | 12 |
| `Art of Defence Stacked$.scx` | 27 | 5 | 0 | 0 |
| `Battlestack! v1.5.scx` | 37 | 6 | 46 | 2 |
| `Cat N Mouse -Cpu -Stack v.2.scx` | 64 | 5 | 21 | 0 |
| `5-Way Stacked v6.scx` | 3 | 5 | 0 | 0 |
| `Choose Your D 10way Stack!.scm` | 51 | 6 | 1 | 0 |
| `New Stack Defense (3.01).scx` | 86 | 8 | 1 | 1 |
| `Maze Defense 4.9 stack!.scm` | 65 | 24 | 1 | 0 |
| `Income Defense vFinal.scx` | 35 | 0 | 20 | 0 |
| `Poker Defense 5.0.i.scx` | 105 | 0 | 75 | 1 |
| `Random Bunker Def v.1.2b.scx` | 89 | 42 | 18 | 0 |
| `Diplomacy - 1939.scx` | 78 | 0 | 23 | 0 |
| `Impossible Defence 1.1.scx` | 17 | 0 | 0 | 0 |
| `Nuke Defense.scx` | 31 | 0 | 34 | 0 |
| `Random Beacon D 2v0.6.scx` | 74 | 114 | 105 | 0 |


## Reproduce

Prepare the native engine and have a C++17 compiler, JDK, and the included test JSON JAR available. Fetch and inspect the exact pinned public map variants:

```sh
python3 tests/scan_ums_corpus90.py --download
python3 tests/run_ums_corpus90.py
```

Map archives and extracted CHKs remain in ignored `build-native/ums90-maps/`. The scanner writes a local adapter for the existing native integration runner:

```sh
python3 tests/build_native_host.py ums_integration89 --skip-prepare
python3 tests/run_ums_integration89.py --data /path/to/owned-game-data \
  --corpus build-native/ums90-maps/native-corpus.json --skip-fixtures \
  --frames 6000 \
  --expect-rejection 'Desert Strike v0,996.scx=This map uses extended unit owner 254. Extended-player map compatibility is not available.' \
  --expect-rejection '5-Way Stacked v6.scx=This map uses extended unit owner 160. Extended-player map compatibility is not available.' \
  --output validation/ums-corpus-native90.json
```

Some multiplayer scenarios deliberately end immediately when all other human slots are empty. For those scenarios, `UMS90_KEEP_HUMANS=1` keeps every map-defined human slot occupied as an idle peer and uses the network simulation/save path. This is optional and does not change ordinary fixture tests. Results explicitly record `keepHumanSlots` and `idleHumanPeers`. Idle slots do not make unit selections or play a full match.

Bounded host simulation/render/save tests, feature scanning, Android installation, and complete playable-map verification are different checks. Neither a successful import nor an unattended simulation proves that every objective or gameplay route works.

`Desert Strike v0,996.scx` and `5-Way Stacked v6.scx` contain preplaced units owned by out-of-range player IDs (254 and 160 respectively). These variants remain unsupported. Their exact admission errors are tested separately and are never counted as successful runnable-map sessions. The runner records `successfulExternalMapRuns` and `verifiedUnsupportedRejections` separately.
