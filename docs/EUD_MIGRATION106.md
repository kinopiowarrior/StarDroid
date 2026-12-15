# Valid old saves in test106

The retained migration gate reads twelve genuine saved games: ordinary UMS,
Classic EUD and Modern EUD saves from each of schema15, 16, 17 and 18. The first
nine fixtures retain their original exporter provenance. The three schema18
fixtures are produced by the immutable delivered test105 engine, after checking
its source archive and reconstructed engine hashes.

`tests/export_migration106.py` builds that genuine test105 writer. The EUD
fixtures retain nondefault mouse capture, disconnect clock, chat recipients,
queued-command backing bytes, unit words, pause quotas, damage factors, redraw
requests and captured image palettes. The queue length stays zero, so its
retained backing bytes are valid inactive storage.

`tests/run_eud_migration106.py` compiles one current test106 reader. It checks
each fixture and map against the producer receipt, deliberately changes the
live fields to different values, then restores the genuine old save. It checks
older defaults and test105 field preservation, re-encodes schema18, and compares
three actual 120-frame continuations for every fixture. The canonical result is
`validation/eud-migration106.json`; this document does not substitute for that
current source-bound result.

This positive gate covers valid old string tables. The separate native text106
gate checks a genuine test105 checkpoint containing the affected collapsed
Single Dark Defense table. That checkpoint must be rejected without altering
the running state. Test106 retains schema18 and does not invent a conversion for
that inconsistent old table.

No candidate writer manufactures an older-format input. Game archives, generated
save files and private test inputs are excluded from the source and APK packages.
These are native host checks, not physical Android testing.
