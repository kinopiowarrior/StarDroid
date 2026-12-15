# Retained regression checks in test105

`tests/retained105.py` rebuilds the retained memory, palette, graphics, vision,
redraw and pause suites against the current engine. Each report records its
complete native source inventory, test and helper files, executable hash,
input hashes and stability during the run. Historical reports remain intact;
the new receipts are `validation/eud-retained-<suite>105.json`.

The test105 adapters make these explicit harness adjustments:

| Suite | Adjustment |
| --- | --- |
| Memory | The raw movement byte value 3 must round-trip under test105's supported byte range; the focused movement suite checks its actual consumers. |
| Palette | A separate copy preserves the test104 assertions and changes the runtime engine guard from 104 to 105. |
| Graphics, vision, redraw | Separate wrappers add a compile-time engine105 guard to the retained assertions. |
| Pause | The current engine guard is 105 and the current forged-save default is schema18; the explicit older schema16 case remains. |

The graphics suite's optional historical schema15-to-16 migration entry point
is not invoked by this runner. The separate test105 migration gate restores
nine genuine schema15, 16 and 17 saves and checks actual continuations and all
new defaults; see `EUD_MIGRATION105.md`.

`tests/retained105_audio_flow.py` rebuilds the actual native map-audio flow and
checks WebAudio lifetime and the production Java presenter. The independent
decoder suite has its own complete audio-source receipt. These are host tests;
they do not claim physical Android playback or complete community-map runs.

Only current, passing, source-matching JSON receipts qualify for the final
release. This document does not independently establish a passing result.
