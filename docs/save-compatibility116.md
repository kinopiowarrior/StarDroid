# test115 to test116 compatibility

The release uses native replay engine116, Nearby116 and Room84. Save schema22 is unchanged.

Corrected archive filename hashing can resolve non-ASCII map payload and sound names that were previously missed. Those files can affect map behavior and transmission timing, so different simulation versions must not mix. Earlier StarDroid replays require the app version that recorded them. All multiplayer participants must update.

## Genuine baseline evidence

The exporter compiles against the actual delivered test115 runtime, verified against `StarDroid-1.1.1-UMS-test115-source.zip` SHA-256 `6a6c5cde090dd34e721d20dbcf3bb834f7641cdf0550c7920584f896cac0ac14`. It does not manufacture old saves or replays by changing the candidate's version header.

Six contexts cover Easy, Normal, Hard, Original, Normal team play with all Match Options, and ordinary UMS. The sealed baseline includes six real schema22 saves, six engine115 replays, complete recorded frame-hash traces and 240-frame continuation traces.

## Candidate checks

The explicit release policy is `--engine 116 --nearby 116 --room 84 --replay-policy reject`.

The current-runtime probe requires exact restoration of each baseline save's frame, world hash, CPU policy, team setting and Match Options. It then checks deterministic 240-frame continuation under116, a schema22 re-save roundtrip, and clear rejection of each genuine115 replay before replacing the running game. It does not require116's future behavior to match115 where a corrected simulation path applies.

Production Nearby and Room host/guest callbacks must accept the current version and reject the actual115 versions (Nearby115/Room83) and older114 versions (Nearby113/Room82) before starting simulation.

The canonical final receipt is `validation/save-compatibility116.json`. Its source, input and executable hashes must match the release tree. The compatibility probe also has an acceptance/parity branch for unchanged-engine work, but that branch is not the test116 release policy and must not be presented as current evidence.

## Limits

These are native host and JVM checks with the supplied original game archives. They do not establish physical-device or radio behavior, compatibility of every historical save, or a full playthrough of every community map. Localized original game archives that were not supplied are not claimed as tested.
