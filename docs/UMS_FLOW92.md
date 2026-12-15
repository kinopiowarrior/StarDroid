# UMS trigger flow, build92

`patches/native-ums-flow92.patch` fixes three verified gaps in the baseline 91 trigger engine.

- A single-player human trigger owns its Pause Game until its explicit Unpause Game or completion. The ownership bit prevents unrelated trigger completion from releasing the pause and prevents repeated Pause from reacquiring it. Waits and triggers still advance; game clocks and unit simulation remain paused. Multiplayer, computer and neutral owners retain the existing no-op behavior.
- Encoded cinematic skip flags suppress presentation/wait actions before checking the owner's shared Wait slot. Legacy actions 58/59 set and clear the wait-skip guard. The importer recognizes these two classic actions while still warning for unknown action 60 and extended conditions. This does not add keyboard Escape routing.
- The CHK trigger record's final byte supplies the initial action cursor when the in-progress flag is set. It is bounded to 64. A preserved trigger resets to action 0 and checks its conditions on later executions. Disabled actions and triggers stay disabled.

Pause ownership and cinematic flags use the existing serialized running-trigger flags. The cursor already has a serialized runtime field; the added trigger field is immutable map metadata. No save-schema field was added. The parent build bumps the simulation/replay compatibility version for changed behavior.

## Evidence

These are implementation reports from firsthand engine testing/reverse engineering, rather than assumptions about editor labels:

- [scmJS trigger record](https://docs.scmjs.dev/triggers/the-trigger-record/): byte 2399, in-progress flag, cinematic flags, automatic unpause on trigger completion.
- [scmJS actions](https://docs.scmjs.dev/triggers/actions/): Pause/Unpause applicability, pause clocks and legacy actions 58/59.
- [Heinermann's reverse-engineering notes, post178](https://staredit.net/topic/15514/8/): independent confirmation of pause ownership, completion cleanup and wait-skip flags.

## Verification

Run `python3 tests/run_ums_flow92.py --data /path/to/caller-owned/MPQs`; `--engine-dir` selects an isolated candidate engine. The report records source/archive/binary hashes and rejects source changes during execution. No caller archive or community map is bundled by this test.

The focused runtime fixture covers pause completion, unrelated owner isolation, repeated preserved pauses, explicit unpause/re-pause, single-player applicability independent of viewer, exact save continuation, replay clocks, encoded presentation skipping, shared Wait isolation and actions 58/59. It also invokes the prior scheduler/hypertrigger/countdown/result regression (504 checks total). The raw CHK fixture tests initial cursors 0/1/63/64/255, false conditions on resumed triggers, preserve reset, disabled actions/triggers and an invalid runtime cursor (29 checks).

The ordinary Java metadata regression now verifies that actions 58/59 produce neither unknown-action nor EUD warnings, and action 60 still warns. These tests are host execution, not a differential run against the original game or physical-device coverage.

Remaining known limitations include smooth/blocking single-player Center View timing, keyboard Escape cinematic skipping and general EUD memory behavior. No claim of complete UMS compatibility is made.
