# Save and multiplayer compatibility — test115

The saved-game format remains schema22. Existing test114 saves load with their recorded rules and Match Options. Continuing a loaded match uses the fixed test115 AI; future frames are not expected to reproduce the earlier AI bugs.

Replay engine115, Nearby build115 and Room protocol83 separate this deterministic AI revision from the earlier runtime. Native replays recorded by test113/test114 require their recording build. A rejected older replay leaves the current match intact. Both host and guest handshake paths reject mismatched multiplayer builds before starting play; both phones should install test115.

`tests/run_save_compatibility115.py` builds an exporter against the exact delivered test114 source, checks that source against its source ZIP and prepared-engine receipts, and writes genuine schema22 saves and valid engine113 replays. It never alters a newer save header to impersonate an older save.

The six contexts are Easy, Normal, Hard, Original, Normal teams with all four Match Options, and ordinary UMS. The test115 reader checks each restored world hash, recorded settings, re-save roundtrip and deterministic240-frame continuation. It also opens each genuine older replay and verifies a clear version rejection without replacing the current game. Production Room/Nearby host and guest callbacks are checked against both the actual older build numbers and current build numbers.

These are host native and JVM checks. They do not claim physical Android or radio testing. Earlier save schemas retain their existing readers and historical evidence; this gate focuses on the delivered test114/schema22 boundary.
