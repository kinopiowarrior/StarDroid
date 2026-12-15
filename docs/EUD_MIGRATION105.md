# Save migration in test105

The migration test uses nine genuine saved games produced by the unchanged
engines from test102 (schema15), test103 (schema16), and test104 (schema17).
Each source build supplies an ordinary UMS, Classic EUD, and Modern EUD save.
The test105 writer is never used to manufacture an older-format input.

`tests/export_migration105.py` verifies every source file from the delivered
104 source archive and every reconstructed engine hash before compiling its
small fixture exporter against that exact runtime. The schema17 EUD fixtures
retain nondefault pause allowances, a changed damage factor, a pending screen
redraw request, and an image palette captured before a later DAT edit.

`tests/run_eud_migration105.py` verifies the provenance and every input hash,
then compiles the current candidate. The reader deliberately contaminates live
state before restoration, checks old fields and new mouse, disconnect, chat
recipient, queued-command length and all backing bytes, flag relationship,
and per-unit word defaults, writes a
new schema18 save, and compares three actual 120-frame continuations per old
fixture. Save/load checks also preserve independent captured palette state and
pause quotas. The final current-build JSON receipt records the outcome; this
document alone is not a claim that the candidate passed.

Game archives, old saves, and original map bytes are private test inputs and
are excluded from the APK and source ZIP. The generated fixture maps belong
in the separate test-map archive when they are explicitly listed by the
release plan. Host validation does not substitute for physical Android tests.
