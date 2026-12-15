# StarDroid 1.9.74 campaign checks

This suite uses Normal difficulty. The optional Hard adjustments and enhanced skirmish AI have different design goals.

## Verify the release

From the extracted source root, run the following with the distributed signed package. Python 3.12 suffices. The verifier recomputes the counts, checks the payload against the signing receipt and checks the source manifest.

```sh
python3 tests/compare255/verify.py /external/StarDroid-1.9.74.apk
```

## Run against your own local data

Linux requires GCC and G++ with C++17 support, zlib headers, GNU patch, Python 3.12, Unicorn and enough RAM for a large C++ translation unit. Use a new work directory. Place your matching StarCraft.exe, StarDat.mpq, BrooDat.mpq, patch_rt.mpq, StarCraft.mpq and BroodWar.mpq in the data directory. The reference routine test checks the executable hash. The source contains no PC program, game archives or private snapshots.

```sh
JOBS=4 bash tests/compare255/run.sh /external/data /external/run255
```

The script builds separate host test programs. The release measurements used the same entry points joined in one executable for compilation speed. The observer is a temporary copy with script logging, route inputs and optional pre-load seed control. The application contains no test seed override. For a before/after check, use observe.py on a prepared build 254 source tree with its own output directory, compile its trace and openings programs the same way, then run measure.py on each. Run workers.py with the data directory, an output prefix and the two openings programs in build order. Each worker scan uses the unmodified startup seed. The longer Eye for an Eye trace uses mission 108, profile -1, Normal 0, checkpoint 0 and 5000 steps. Compare columns 15 and 16 with zero-based indexing.

## How to interpret the numbers

- Each of the 64 catalog entries runs idle for up to 60,000 steps and with attack, defense and raid inputs for up to 24,000 steps each. The 16 earlier stall cases also run for up to 120,000 steps with invulnerability enabled. A mission result stops a run. Those long stress scenarios deliberately alter survival.
- An attack waiting on the same script instruction is polled every 31 ticks. A retry span above 3,000 ticks is flagged. Time spent in dialogue, scripted waits, town construction or a branch that never reaches an attack can escape that check.
- The selector test gives the PC routine the same state and random input as the port. It checks the staging region, destination and output random state, including a decision that finds no suitable region. Only entries reaching a selector contribute to this count. A departure counts a nonempty wave leaving its gathering phase.
- The independent comparison reuses nine numeric PC recordings from seven missions in tests/compare254/pc. The PC program ran under Wine in a guest with a display workaround. For each recording the observer reverses the generator from its observed frame-zero value using fixed setup draw counts. Both builds receive the same initial value before map setup. The comparison joins literal frame numbers and never reseeds during play. Match counts cover the 46 recorded columns, including unit totals and composition hashes per player, stocks, current staging, elapsed time, random state and the head script. This samples a fraction of the world state.
- The three extra PC recordings in pc/ also have 64 random-source counters. They are evaluated separately. Frame gaps stay unpaired. The five sets of hangar charges on Omega were checked against player 1's mineral changes through frame 101, using zero-based slots.
- Save checks compare bytes after reload and compare simulation and AI hashes for up to 720 further steps. The camera deadline is held expired for byte comparison. The release also loaded 16 private build 252 saves with 19 blocked instructions using tests/compare253/migrate.cpp. See tests/compare253 for the older capture method.
- Twelve Weave observer games span three race pairings and four skirmish difficulty settings. The suite compares all 1,800 network hash samples against the 1.9.72 baseline.
- Workers are sampled in active computer towns, grouped by mission and owner. A unit on orders 79 through 90 counts as harvesting. This includes travel and waiting. An eight-mineral increase is a net stock change and can miss simultaneous spending.

The release results are under results/ and validation/campaign255.json. The measurements do not establish PC parity in full missions, all trigger branches, rendering, sound or device performance.

## First Strike recruitment

The program assembly.cpp exercises the Normal campaign attack manager in the test observer. The live runs retain the independent starting seeds and report each transition and player visit. The projection starts a separate copy of First Strike at step 1,883 and temporarily hides zero through four trainees from the recruitment scan. No frame advances during this projection. With four positions to fill, three trainees leave one open position. A trainee can defer a call-up but cannot leave with the group.

The pc_recruits.py reference tests exercise 60 PC combinations of assigned units and incomplete production, including paired eggs. Another 38 PC checks cover health, shields and infantry exemptions. The assembly tests use the StarDroid engine, with five projected counts per seed. These samples do not establish identical troop selection in independent play.

The extra First Strike recording in pc/first-strike-staging.csv is excluded from the nine main recordings. It stores sampled player 1 counts and the staging field from an additional PC run. A blank means no unit sample on that frame. The troop count uses movement order 158. The main trace clears on 3,190 and the extra trace on 3,376. Both StarDroid traces clear on 3,066. The first gathering point agrees. The mixes of units under construction still differ.

Run first_strike.py with the data directory, the two trace executables in build order and an output CSV to repeat the 24-seed check. It samples the two StarDroid builds only. The median staging clear moved from 2,973 to 3,128. This is a sensitivity check. There are no PC traces for the other 23 seeds.
