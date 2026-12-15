# Gameplay fixes in test113

An SCV selected in touch mode now treats a tap on its unfinished Terran building as a construction order, and a tap on a damaged allied Terran mechanical unit or building as a repair order. This uses the engine's existing contextual-order and permission checks, so costs, ownership, completion, hallucination, and transport rules are shared with desktop right-click. Other owned targets remain selectable; selection mode still explicitly selects.

Construction reservations now require a live SCV actually executing construction on that building. A stale connection to a dead, stopped, or reassigned SCV cannot block its replacement. An active builder still reserves its building, and resuming does not charge the already-paid construction price again.

Repeated Unburrow commands now leave an active or queued transition alone. A surfaced Lurker ignores Unburrow, while cancelling an initial Burrow and unburrowing from combat still use the existing animation and collision lifecycle. No new persistent simulation fields are introduced.

Implementation is reproduced by `patches/native-gameplay113.patch`, applied after the test112 patch stack. The generated native entry point mirrors the source in `native-engine/web/wasm_main.cpp`; the patch is the authoritative reconstruction input.

## Verification

`python tests/run_gameplay113.py --data /path/to/caller/game-data`

The source-bound runner acquires the shared native compiler lock before hashing compiler inputs. It builds and runs original CC0 scenarios, then emits `validation/gameplay113.json`. Coverage includes actual Android tap routing and desktop context commands; paid construction with destroyed, stopped, or follow-reassigned builders; repair HP and mineral/gas spending; ineligible targets and no-resource repair; initial-burrow cancellation, repeated unburrow and post-transition movement; save continuation, replay frame hashes, and two-player lockstep/checkpoints with single versus repeated unburrow commands.

Caller MPQs are required and are never packaged. Generated scenarios are regression-only; they are not community maps. Native input-path checks do not substitute for physical Android touchscreen testing.
