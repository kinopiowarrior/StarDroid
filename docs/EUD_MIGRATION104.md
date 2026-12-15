# Save migration checks for schema17

The final test104 run passed 4,084 assertions over all six genuine old saves and
2,160 actual continuation frames. Sources and inputs remained unchanged during
the run; `validation/eud-migration104.json` binds the result to the final native
sources and binary.

`tests/run_eud_migration104.py` reads full saves produced by the unchanged
test102/schema15 and delivered test103/schema16 engines. The candidate does not
write its own purported old-format inputs. Before compiling, the runner verifies
the baseline exporter receipts, every save and manifest, and the original fixture
maps. It records the native source tree, resulting binary, input hashes and
source/input stability in `validation/eud-migration104.json`.

Both baseline sets contain ordinary UMS, Classic EUD and Modern EUD worlds at
frame120. Schema16 additionally records authored damage and redraw values, and
an existing modifier9 image whose saved images.dat palette byte is 2 or 3.
The migration test deliberately changes the discarded live DAT palette to7
before loading, then verifies that the migrated image capture comes from the
saved overlay. Every other allocated live image and available fog-image copy is
checked against its restored DAT state too.

For each of the six genuine saves, the test checks that the new pause allowances
default to3 for all eight players and that the saved game is unpaused. Schema15
must receive the test103 damage/redraw defaults; schema16 must preserve its
existing values. It then compares three continuations of120 actual advancing
frames: the first migration, a second read of the original old save, and a read
of its schema17 re-save. Every frame's synchronization hash and the final
canonical world must agree.

Additional schema17 round trips preserve nondefault pause bytes and a paused
state. For the two deliberate image fixtures, a later DAT edit to5 must remain
independent of the existing captured palette2/3 through save and restore.

```sh
python3 tests/run_eud_migration104.py --data CORE_DIRECTORY \
  --schema15 GENUINE102_SAVE_DIRECTORY --schema16 GENUINE103_SAVE_DIRECTORY \
  --provenance15 validation/eud-migration-export103.json \
  --provenance16 validation/eud-migration-export104.json \
  --compile-lock SHARED_NATIVE_COMPILE_LOCK
```

The runner takes an exclusive flock on the supplied lock during native
compilation. `--skip-build` requires an exact current-source/binary receipt.
Only a report with `passed:true`, unchanged sources and unchanged inputs is a
passing candidate result. These are native host checks, not a physical Android
test or a complete community-map playthrough.
