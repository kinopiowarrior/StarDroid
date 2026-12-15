# Map filters — test114

- Blood Bath now appears under Melee. The classifier recognizes both the original Blizzard melee defaults and the later StarEdit defaults. It does not use map titles or filenames as exceptions.
- UMS contains only confidently classified non-EUD maps. EUD remains its own filter and continues to launch with Use Map Settings. Uncertain or protected inputs remain under Unclassified unless an actual EUD signature is detected. Melee also excludes EUD and uncertain inputs.
- Already-imported maps are rescanned once after upgrading from 113. The catalog keeps the original date added; filters and sorts then use cached metadata normally.

The original default triggers in the reference Blood Bath are: no owned units means defeat; no enemy units means victory; elapsed time zero gives the current player 50 minerals. The earlier recognizer only understood the newer Buildings/Opponents/Always forms.

Validation: `python3 tests/run_map_filters114.py --blood-bath PATH --eud-map PATH --java-home JDK`.
The reference map URL and content hashes are in `tests/map_filters114_sources.json`. The supplied map bytes are unchanged and remain outside the distributable source. The native MPQ extractor reads the genuine map archive, and the production Java metadata/catalog/import paths process its CHK.

The current run passed 2257 catalog checks and 59 retained CHK checks. Coverage includes real Blood Bath and Poker EUD classification, old cached Blood Bath reclassification without losing its import date, disabled/comment trigger fields, rejection of custom resource/victory triggers, all 35 filter/sort combinations across 2105 imports, and retained deletion protections. This is targeted host validation, not a physical-device or full-map playthrough.
