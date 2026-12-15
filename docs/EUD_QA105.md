# Broad EUD acceptance, test105

The test104 corpus is the regression baseline: 70 independently passing map/mode/timing combinations. The 28 original archives stay byte-for-byte unchanged. The Modern subset contains indices 0, 3, 10, 15, 19, 21, 22, 23, 24, 25, 26 and 27; Classic contains all 28. Passing combinations are reconstructed from the actual test104 reports and bound by their SHA-256 hashes in `tests/eud_maps105_sources.json`.

## Required evidence

- Execute each map's original authored trigger program and demonstrate real native gameplay activity.
- Supply appropriate authored input. Input-specific test profiles may select a mode, press keys or use native build/train commands; they must not rewrite a map, mutate trigger state or invoke an authored action directly as a substitute for gameplay.
- Keep the original Keys D-then-W obstruction case as a required failure until a justified engine fix passes it. Solo and unobstructed tests remain separate evidence.
- Continue a genuine native saved checkpoint for 480 frames and compare full serialized world state.
- Compare every replay frame with the recorded live simulation.
- Feed every authored human viewpoint the same complete command stream and compare shared hashes.
- Preserve every passing test104 mode, even when the complete map profile remains failed.
- Keep authored early terminal behavior separate: Futbol no-opponent victory and God Tower one-Pylon defeat receive exact condition, timing, save and replay checks; their historical duration gates remain visible.
- Keep original-map controls separate from ordinary Move coverage. Preserve all seven strict companions: Bounce Classic/Modern occupied multiplayer, true solo and one-human LAN, plus Random Hero Modern occupied multiplayer. Bounce now exposes a source-backed classic placement nonprogress case after shrinking preplaced unit dimensions; all three contexts remain failed attempts and are explicitly excluded from supported controls. Its earlier solo-ban and client-context traces remain contextual diagnostics. Random Hero sends only a normal right-button press/release, then requires the original program's 15-byte Select1/Move queue, native selection, matching target and original decoded synchronized event, inactive after release and different from a no-pointer counterfactual. The deliberately immobile proxy need not physically move. This supported companion also requires saved continuation, exact replay and matching viewpoints. Failed companions never become historical gameplay passes.
- Declare supported authored controls exactly: Classic has an empty not-applicable scope with0 required/attempted/passed; Modern requires index27 occupied multiplayer with1 required/attempted/passed. `supportedAuthoredControlScope` and its boolean are checked together. A true Classic boolean does not represent a Bounce control pass.
- Bind results to the final native source hashes, compiled binary, runner, unchanged maps and supplied game archives. Do not promote isolated branch tests to final integrated results.

## Scope limits

These tests cover bounded gameplay and state continuity. They do not establish a winning playthrough, every optional mechanic, physical Android input or two-phone radio behavior. Additional authored-control coverage is reported explicitly. No completed full-playthrough claim is made from startup, idle simulation or an authored early defeat.

## Reproduction

Build with `tests/run_eud_maps105.py --data CORE --maps ORIGINALS --build-only`; `--compile-lock` can select the shared lock during parallel work; its portable default is `build-native/compile105.lock`. Run Classic with `tests/run_eud_corpus105.py` and Modern with `tests/run_eud_corpus_modern105.py` against that same executable. Finish with `tests/summarize_eud_corpus105.py`, which checks both completed reports, their source and binary receipts, logs, inputs and all 70 historical passing modes.
