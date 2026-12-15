# test116 to test117 compatibility

The release uses native replay engine 117, Nearby 117 and Room 85. Save schema 22 is unchanged.

Transport recovery and expansion defense change simulation orders. Earlier StarDroid replays require the app version that recorded them. All multiplayer participants must update.

## Genuine baseline evidence

The exporter compiles against the actual delivered test116 runtime, verified against `StarDroid-1.1.1-UMS-test116-source.zip` SHA-256 `919981e41f7a2c783293b9d0fd4aa231c77eecf51dfd9cfdaa963cc76515a4ab`. It does not manufacture old saves or replays by changing the candidate's version header.

Six contexts cover Easy, Normal, Hard, Original, Normal team play with all Match Options, and ordinary UMS. The sealed baseline includes real schema 22 saves, engine116 replays, recorded frame-hash traces and 240-frame continuation traces. Actual legacy 20-column score records are exported without mutating the simulation.

## Candidate checks

The release policy is `--engine 117 --nearby 117 --room 85 --replay-policy reject`.

The current-runtime probe requires exact restoration of each baseline save's frame, world hash, CPU policy, team setting and Match Options. It then checks deterministic 240-frame continuation under 117, a schema 22 re-save roundtrip, and clear rejection of each genuine 116 replay before replacing the running game. Corrected 117 future behavior need not equal 116.

Production Nearby and Room host/guest callbacks accept the current version and reject the actual 116 versions (Nearby 116/Room 84) and older 115 versions (Nearby 115/Room 83) before simulation starts.

The canonical receipt is `validation/save-compatibility117.json`. Source, input and executable hashes must match the release tree. The probe also supports an unchanged-engine acceptance branch; it is not this release's policy.

The save layout adds no fields. Existing regional defense records are admitted only for the native skirmish policies as well as their existing authored contexts. The transport validator accepts the already-existing phase 2 only for valid builder delivery, retaining rejection of invalid combat airlift phase 2 states.

## Limits

These are native host and JVM checks with supplied original game archives. They do not establish physical-device or radio behavior, compatibility of every historical save, or a full playthrough of every community map. A separately repaired map must be started as a new match; it cannot replace map bytes already embedded in an older save.
