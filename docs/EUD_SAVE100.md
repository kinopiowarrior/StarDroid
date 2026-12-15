# Save compatibility in test100

Test100 writes schema13 saves and reads schemas1–12 subject to the existing map,
original-data and feature checks. The additional record stores the original
single independent moving-flingy slot used by `uflunstable`: active state, sprite
reference, type, position, motion values and dormant values retained on reuse.
Snapshots never contain host-memory pointers. Older saves initialize this newly
implemented slot empty.

Candidate snapshots are decoded separately before replacing the current game.
The new record rejects invalid slot identities, unit targets, movement modes,
missing active sprite/type, inactive attached sprites, free sprite references,
and sprites already owned by another live object. EUD sprite owner edits remain
valid; the initial owner0 is not imposed again during restore.

`tests/run_eud_save100.py` retains genuine95–98 migration and adds saves generated
by the unchanged99 engine for ordinary play and both current EUD timing profiles.
Each99 fixture starts at frame120 and is compared through frame360 using the
complete schema12 world projection. The EUD fixtures include raw animation
state, a live terrain marker, bounded opaque memory and exact saved host bytes.
This comparison intentionally excludes fields first added in100. Current100
roundtrip checks independently compare the new world and deterministic hash.

Native replay files remain tied to their exact engine build. The unchanged99
exporter records and self-replays720 frames for each of the three modes, including
actual movement;100 then verifies that parsing and opening these original files
report the version mismatch without replacing the live game. This is not a claim
that100 can play99 recordings. The three old-engine self-checks establish that
the rejected fixtures were valid recordings rather than damaged files.

The final current-source receipt is `validation/eud-save100.json`. Older exporter
binaries are reused only with verified source/binary/input hashes; saves and
replays are freshly exported for the final run. These checks run on the native
host with caller-owned original data, not a physical Android device.
