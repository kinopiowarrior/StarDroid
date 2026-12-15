# EUD continuation compatibility in build168

New matches enable the bounded EUD additions introduced in build168. A saved
match or replay keeps the capability of the engine that started it. This matters
even when an older map used error recovery: an unsupported read/write contributed
recovery diagnostics and could take a different trigger branch.

Snapshot schema26 stores one strict boolean in the header after Match Options.
It occupies bytes88–95 using the existing eight-byte scalar encoding. Schemas1–25
decode the capability as false. The flag is part of the isolated candidate state;
failed metadata, world, or overlay validation cannot change the running match.
The ordinary world serialization is unchanged. The snapshot checksum covers the
new header field.

New EUD matches include a capability marker in the multiplayer checksum. Disabled
capability retains the previous checksum exactly, and ordinary non-EUD matches do
not add the marker. The immutable asset signature for schema26 also binds the
original order weapon, technology, and animation columns. Historical save and
replay signatures still use their older recipe.

Replay engine168 continues accepting engine160 and161 recordings. Those recordings
disable the new fields before simulation starts and use the schema25 asset
signature. Their cached replay snapshots store false in schema26, so both cached
and frame-zero seeks retain the same behavior. Saving/loading an ordinary game
while replay playback is active remains prohibited.

A fresh game is required to use new EUD support on a previously saved map. Loading
an old EUD save deliberately keeps its old behavior; it is not silently upgraded.

Validation is split between `tests/run_eud_capability168.py` (new snapshot metadata,
both capability values, rollback and continuation) and the real-engine legacy168
export/verify harness (genuine161 saves and replays, recovery counters and seeks).
The metadata suite uses original CC0 fixtures and caller-owned game archives.
