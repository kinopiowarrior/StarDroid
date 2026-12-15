# Shared EUD data additions in test99

These adapters apply to every EUD map. They do not recognize map filenames or bypass a map's trigger program.

## Images.dat filename columns

All 999 rows of the seven DWORD filename-index columns are writable per game: GRP (`0x668AA0`), shields (`0x66C538`), attack (`0x66B1B0`), damage (`0x66A210`), special (`0x667B00`), landing dust (`0x666778`), and lift-off (`0x66D8C0`). Masked writes retain all unaffected bits. Values persist in the existing typed DAT overlay, save state, and synchronized hash.

Retail loads GRP/LO pointer caches from these columns during asset startup. A later filename-index write does not reload those assets. The native damage-overlay consumer still observes the live damage index's zero/nonzero gate and uses the original cached LO pointer. The static reference inspector verifies both the startup loader and that consumer. Optional external replacement-PNG packs are outside this tested consumer scope.

## Bounded BWGame storage

Aligned DWORDs from `0x58F44C` through `0x5967EC` inclusive are retained as per-match raw storage: 7,401 words. The pinned BWAPI layout identifies an opaque 29,604-byte tail in the 96,000-byte BWGame structure; the admitted aligned range excludes the preceding mixed player-color word and includes the final structure-alignment bytes. The original PE initially zero-fills this range. Verified retail save/load paths preserve the whole 96,000-byte block.

This is a bounded compatibility model for the opaque tail, not proof that no retail subsystem can access it indirectly. The direct-address scan finds no instructions naming an address inside the aligned tail, which is supporting evidence rather than exhaustive data-flow analysis. God Tower Defense5's original trigger program reads every bit of death-counter unit436 (`0x58F524`) and contains the matching 32 Add operations; allowing only a zero read would not implement that program.

New words read as zero; masked writes merge normally, and writes restoring zero remove sparse entries. Schema12 admits this bounded range plus the original eight trigger-head scratch words. Older schemas retain their original count and address contract. Unknown addresses outside supported banks still fail explicitly.

## Unit collision and uniqueness

The gathering status bit (`CUnit+0xDC`, bit23) changes the native collision policy. A raw write does not synthesize the harvest-reset order that the ordinary worker helper queues.

The classic uniqueness byte (`CUnit+0xA5`) accepts legal five-bit values0–31. A changed value invalidates older unit handles while leaving raw unit pointers intact; upper native generation bits are preserved for expanded pools. Validation occurs before either the generation byte or neighboring secondary-order byte is changed. Values32–255 remain explicitly unsupported.

## Evidence and limits

Requirement storage is validated at trigger-pass boundaries and during save loading, while each requested requirement program is parsed and checked by its actual consumer. An unused or temporarily staged offset no longer causes every other action to fail. Attempting to use an out-of-bank or malformed program still produces an explicit error; saving raw table bytes never executes dormant programs.

UMS replay headers preserve authored COLR bytes0–255, matching map loading. Personal Wall Defense uses original color22 for three slots; rejecting its recorded header at16 prevented replay after otherwise successful gameplay. Non-UMS replay colors remain limited to0–15. Out-of-palette values keep the existing bounded owner-color display fallback; this does not emulate the original executable's adjacent palette memory.

`tests/inspect_eud_data99.py` verifies exact static instruction bytes in the supplied 1.16.1 executable without executing it. `tests/run_eud_data99.py` checks the full storage range, masks, invalid save rejection, legacy schema rules, actual damage-cache and collision consumers, generation invalidation, native movement, save continuation, and every replay frame from two viewpoints. `tests/native_eud_views97.cpp` retains all7×999 filename-row checks under the new persistent semantics.

Original-map results are recorded separately in the Classic19 and Modern4 corpus reports. A focused adapter test does not establish full-map compatibility, a winning playthrough, or physical Android testing.
