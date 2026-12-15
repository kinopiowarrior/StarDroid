# Campaign AI tests for build 253

## Verify the measurements

Use Python 3.12 with assertions enabled in the extracted source root. The verifier checks the archived files against the snapshot, reads every file in the APK, checks the release hash and recalculates the results from the recorded observations. This step needs no game installation.

```sh
python3 tests/compare253/verify.py /external/StarDroid-1.9.72.apk
```

## Run the simulations again

Use Linux, Bash, GNU C++17, zlib headers, Python 3.12 and Unicorn 2.1.4. Extract a separate copy of StarDroid-1.9.71-audited-source.zip. The older unamended source omits the follow-up probes. Supply StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq, BroodWar.mpq and the matching StarCraft.exe in one folder. The PC harness checks the executable hash. Pick a new private work directory outside the source roots. It will contain extracted game inputs and saves.

```sh
JOBS=3 bash tests/compare253/run.sh /external/StarDroid-1.9.71 /external/pc /external/run253
```

The runner prepares both source trees, builds the probes and writes its results under the new directory in summary/. Change JOBS to set the number of concurrent campaign runs. The two trees share the unchanged host backend and video decoder. The observer works on private copies and is absent from the APK. The executable probes run isolated 1.16.1 functions with reconstructed input states.

## How to read the measurements

- validation/campaign253.json has a row per entry and mode. The initial comparison used build 252 on Normal. Both build 253 modes used the same default opening with no player input. Each run stops at a mission outcome or after 120,000 simulation steps.
- An attack wait is a consecutive series of attack_do checks at one instruction, 31 AI ticks apart. The first and last checks determine its span. The test flags spans above 3,000 ticks to allow for the 180 game seconds at 16 ticks per second, a region visit and another script check. The threshold is a reporting rule. It never changes the simulation.
- terminalLongPolls contains waits where the test stopped before the next retry. The end of a run can interrupt a temporary delay. The report distinguishes prolonged waits from proof of permanent deadlock.
- The observer records troop counts when the gathering state changes. A nonempty launch means the AI issued the departure decision with a group. Units may already be fighting. A launch count alone cannot establish arrival or damage.
- The migration test loads saves made by the previous engine in all 16 flagged entries. It measures how many simulation steps the selected instructions need to advance. The byte comparison expires one wall-clock camera-focus timer before saving. It leaves simulation state and the AI clock alone.
- The PC tests compare the staging region and goal using four seeds and two unit types at 22 waiting script sites. Separate Omega checks cover dispatch, unfilled parties, ordinary and quick deadlines, and the actual PC region cursor. A fresh mission consumes random numbers elsewhere too, so its selected regions can differ from the controlled fixture.
- The skirmish control compares 12 observer matches on Weave across four difficulties. It samples the network simulation hash every 120 steps through step 18,000. It does not compare video or sound.
- validation/observations253.json.gz holds the counters, instruction traces, projected decisions, save results and skirmish hashes. The short script identifiers and instruction offsets identify the measured paths. No maps, unit snapshots, executable code from the PC game or save files are included in these observations.
