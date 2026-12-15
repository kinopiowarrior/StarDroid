# StarDroid 1.9.75 campaign tests

The comparison uses Normal campaign settings with Hard off. It covers the 64 original campaign entries. Each of the tests below answers a different question.

## Check this package

From the extracted source root, use Python 3.12 with assertions enabled.

```sh
python3 tests/compare256/verify.py /external/StarDroid-1.9.75.apk
```

The verifier checks file hashes, native libraries, APK payload and signing receipts. It recalculates validation/campaign256.json from the included numerical tables. These checks need no game installation. The distribution signature itself can be checked independently with the Android SDK's apksigner.

## Run the simulation

Use a Linux host with Python 3.12, GCC with C++17, zlib development headers, make, patch and the Python unicorn package. Use the same local game data as the PC reference. DATA should contain StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq, BroodWar.mpq and the original 1.16.1 StarCraft.exe. Paths are case sensitive. Keep WORK outside the source tree since it will hold temporary maps and saved states. Start with a new directory name.

```sh
JOBS=4 bash tests/compare256/run.sh /external/DATA /external/WORK
```

The runner prepares a disposable observer. An older scenario directory is optional. Set PRIOR_SCENARIOS to the 1.9.74 scenarios directory to rerun the schema 66 migration checks. The release results also include 16 earlier migration fixtures held separately.

## How to read the numbers

- The nine existing PC recordings cover seven missions. Each comparison checks 46 values including time, player resources, counts, composition, the leading script, staging and random state. Fields can disagree together. The complete game state is larger than these 46 values.
- Five new PC starts each have 591 records. The 110-value check includes the same 46 fields and 64 random-call counters. The pre-load seed is recovered by reversing the recorded number of setup draws. Neither the world nor the random generator is corrected after initialization. The recorded PC executable was unmodified. The offline Wine setup used a temporary display workaround in Storm. The separate Trial of Tassadar recording did not complete.
- Three prior recordings with detailed random counters are checked independently. Observed unit positions in The Trump Card and First Strike compare identity, owner, type, coordinates and primary order. Missing units count as mismatches. These measures overlap with the other recordings and should not be added together.
- The 272 simulations use four profiles per entry plus extended survival runs for 16 previously flagged entries. The survival runs hold the scenario open to exercise later orders. A route comparison evaluates the PC selection routine with the same inputs, including the random generator state. It cannot establish the same independent arrival time or the same combat outcome.
- The worker, priority queue and Observer probes use the local executable as an isolated reference. The worker test stubs reachability and dispatch to measure field selection. The queue test checks the production heap used by the Android code, including equal priorities and overflow. The Observer test checks PC requests across races and script settings with no competing regional demands.
- In the continuation tests, the simulation advances, restores the checkpoint, and repeats identical inputs. The checks include guard assignments, pending jobs, bunker training slots, AI state and the simulation hash. The skirmish controls use the existing 1,800 reference checkpoints. Hard campaign balance is outside the comparison.

## Locate a difference

Run `python3 tests/compare256/differences.py` to print CSV rows for the first differing frame in each of the nine main recordings and the five additional openings. The last two samples show the first differing unit in each trajectory recording. Player indexes in those columns start at zero. A missing position has coordinates and order set to -1. The first recorded difference can occur after the decision that caused it. The records are observations of selected fields.
