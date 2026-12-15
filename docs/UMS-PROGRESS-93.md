# UMS progression checks — build 93

The progression harness issues normal recorded player commands in three unchanged
maps. It does not alter map chunks, trigger actions, resources, unit health, or
victory conditions. Original maps and game MPQs remain caller-supplied inputs.

`tests/run_ums_progress93.py` builds the production host runtime, records input and
source hashes, and writes `validation/ums-progress93.json`. Each scenario records a
save at frame 2400, continues to frame 3600, restores the save, and compares the
serialized world and relevant campaign state. It also reopens its own replay
and compares the multiplayer simulation hash after every recorded frame.

The source inventory includes `web/campaign_ai.h`, extended-unit storage and command
code, native save/replay code, and the generated host bridge. The report fails if
any tracked source or input changes during the run. A per-frame watchdog and an
outer process-group timeout prevent abandoned probes from continuing indefinitely.

## Verified frozen-build results

The final run passed 45,966 checks. All 35 tracked sources and all caller inputs
remained unchanged. Every map passed its save continuation and full recorded-frame
replay comparisons.

| Map | Frames | Observed progress | Outcome |
| --- | ---: | --- | --- |
| Eclectic Defense v1 | 11,656 | Easy/Terran infantry, level 5, 73 Marines at peak, 232 player combat kills | Natural defeat |
| Lurker Defense SOLO 1.37 | 30,000 | 2049 initial / 2132 peak units, chooser index 3046, Easy, five burrowed Lurkers, 66 SCV cargo returns, original spawn counter 11 | Ongoing; terrain barrier described below, zero player combat kills |
| Maze Defense | 4,277 | 11 construction commands, ten Photon Cannons at peak, 26 player combat kills | Natural defeat |

## Command scenarios

| Map | Player actions | Evidence required |
| --- | --- | --- |
| Eclectic Defense v1 | Move the Civilian to Easy, choose Terran infantry, train Marines, move them toward the upper defense path | Authored difficulty/faction choice, at least 40 simultaneous Marines, at least 100 combat kills, multiple level notices, natural defeat |
| Lurker Defense SOLO 1.37 | Move the Warbringer onto Easy, train Hydralisks and morph Lurkers, move/burrow near the lower path, order the SCV to mine, move the Civilian onto the next-wave button | More than 1700 initial units, a chooser whose unit index exceeds 1700, confirmed Easy vote, normal morph/burrow and resource returns, repeated authored spawn-counter increments |
| Maze Defense | Issue normal Probe Pylon and Photon Cannon construction commands near the first lane | At least five Photon Cannons, at least ten combat kills, natural defeat |

Lurker's recorded spawn counter is the original map's Current Player / Mengsk
death counter used by its wave-button triggers. An increment demonstrates that
the authored spawn sequence advanced; it does not mean an entire advertised level
or boss round was completed. A buried Lurker may correctly use the PlayerGuard
idle order; the test observes its burrow status flag separately.

## Replay admission findings

These original-map runs exposed two recorder/admission inconsistencies, fixed in
`native/replay.h`:

* Maze Defense has valid gameplay chunks followed by a truncated, opaque WAV
  trailer. The game loader accepted the scenario while replay admission rejected
  its own recording. Replay traversal now matches the loader for opaque trailing
  metadata while retaining bounds checks for recognized gameplay sections.
* Lurker Defense uses authored computer owners in slots 9–12 for map objects and
  scripting. Replay admission previously rejected those extra owners. UMS replay
  headers can now preserve them while command identities remain limited to the
  first eight player slots.

Both fixes are exercised through a full replay of the unchanged original map,
in addition to separate malformed-input regression checks.

## Remaining Lurker terrain limitation

The uploaded Lurker map does **not** complete later waves in this test. Its first
runner retains the correct Move order toward `(656,1072)` but stops at
`(466,1072)`: the static terrain region is unreachable. This is independent of
Lurker burrow behavior and player defense placement.

The map contains 540 tiles whose group indices exceed the supplied Twilight CV5
table's 1494 groups. The first barrier uses raw tile 29687, group 1855, variant 7.
The native loader replaces an out-of-range group with tile 0, whose walkability
flags are all clear. The map's other out-of-range IDs are 30145, 30388, 30883, and
31122. `patch_rt.mpq` supplies no Twilight CV5 replacement in the tested input.

As runners accumulate at the barrier, the map's occupancy condition prevents
further wave-button progression. The 30000-frame run reaches spawn counter 11
and remains ongoing, with no player combat kills. A reference original-game or
Remastered comparison is needed to determine whether these IDs depend on
intentional extended-terrain behavior. No map bytes or terrain flags are patched
to force progress. The read-only evidence is in
`validation/lurker-terrain93.json`.

## Reproduce

```sh
python3 tests/run_ums_progress93.py \
  --data /path/to/game-mpqs \
  --lurker '/path/to/Lurker Defense SOLO 1.37.scx' \
  --maze '/path/to/bsxpGG8j-Maze Defense_.scx'
```

Use `--engine-dir` and `--native-dir` for an isolated reconstructed engine/runtime.
The runtime uses the same command, trigger, save, and replay implementations as the
app. These are host simulation checks, not physical Android touch-input tests.
Actual-map save/replay coverage here is single-player; multiplayer determinism is
covered by the separate controlled fixtures and extended-capacity tests.

The JSON receipt is authoritative for exact frames, commands, kills, outcomes,
hashes, and run status. Bounded progression and natural losses are not completed
winning playthroughs, and three maps do not establish general UMS compatibility.

The independent unit-free baseline comparison is preserved in `validation/lurker-terrain-baseline93.json`; its exact diagnostic source is `tests/native_lurker_terrain93.cpp` (arguments: core archive directory, original map path). It confirms the same terrain barrier on unchanged build 92 and build 93.
