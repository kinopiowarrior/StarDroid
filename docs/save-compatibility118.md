# test117 to test118 compatibility

Android version code advances to 118. Replay engine 117, Nearby 117, Room 85 and save schema 22 are unchanged because this release does not change the native simulation or network command policy.

## Genuine baseline evidence

The exporter compiles against the delivered test117 runtime, verified against `StarDroid-1.1.1-UMS-test117-source.zip` SHA-256 `bc517146da76135d75318f16ac3f787a0838d0825f259b8f2daa8e8553707c07`. Old saves and replays are produced by that actual runtime, not by rewriting candidate version headers.

Six contexts cover Easy, Normal, Hard, Original, Normal team play with all Match Options, and ordinary UMS. Baseline artifacts include real schema 22 saves, engine117 replays, recorded frame hashes, 240-frame future traces and the native score records.

## Candidate checks

The release policy is `--engine 117 --nearby 117 --room 85 --replay-policy accept`.

Each save must restore the baseline frame, world hash, CPU policy, team setting and Match Options exactly. The next 240 frames must also equal test117, followed by deterministic re-save and continuation checks. Genuine test117 replay playback and seeking must match the original frame hashes.

Production Nearby and Room host/guest callbacks accept both test117 and test118 protocol versions and reject incompatible test116 versions before simulation begins. No live radio connection is claimed by these callback tests.

The canonical receipt is `validation/save-compatibility118.json`. Source, input, generated adapter and executable hashes must remain current. The separate original-map report covers the new map's own save and replay scenarios; ordinary baseline scenarios alone are not evidence for those mechanics.

## Limits

These are native host and JVM checks using the supplied game archives. They do not establish every historical save's compatibility, physical device/radio behavior or complete community-map playthroughs. Start a new match to use a newly imported map; saved matches contain their existing map bytes.
