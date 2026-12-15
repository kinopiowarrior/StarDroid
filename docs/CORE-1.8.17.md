# Engine corrections in 1.8.17

Three small differences found while reviewing Open1161HD were independently
reproduced in StarDroid's existing engine. This change edits the existing
implementation; it does not import the other project's engine or AI.

* An unfinished Nydus entrance consumes a Drone and supports cancellation with
  the ordinary 75% refund. Its connected, free exit does not consume a Drone and
  cannot be cancelled for a refund or display an unusable Cancel button. The old
  predicate rejected the entrance.
* The placement fast path must use the same inclusive bounds as its surrounding
  search. The rightmost coordinate is `map_width - 1`; the bottom playable row is
  `map_height - 33`. Previously, a transport unloading at the bottom edge could
  accept an out-of-bounds candidate into the fast path and fail immediately,
  instead of searching nearby for a legal landing position.
* A movement crossing a complete, short terrain contour still collides with it.
  The contour's endpoint-expansion flags do not exempt it from a longer movement
  crossing it. This matters for the long welding-position moves selected by SCVs
  during construction, as well as for the collision query itself.

The corrections change deterministic simulation decisions. All multiplayer peers
must use the same engine build. They are not graphics-mode changes.

## Reproduction

Run `python3 tests/run_core159.py --data /path/to/owned/core-mpqs`.
The input folder must contain `StarDat.mpq`, `BrooDat.mpq` and `patch_rt.mpq`.
No original game data is included in the source package.

The runner compiles the current engine and a control with only this patch
reversed. All three defects must fail in the control and pass in the candidate.
It records dependency hashes, executable hashes, logs and results in
`validation/core159.json`.

The checks exercise actual build/cancel and transport-unload command handling,
resource refunds, Nydus connections, multiple transport/passenger/boundary
combinations, and the production SCV construction state machine. Save-checkpoint
command replay compares each simulated frame's synchronization hash. Deliberately
small, injected terrain contours isolate the collision defect.

This is not a physical-phone run, nor a claim that every external retail replay
matches Blizzard's executable. The generated map and deliberately controlled
fixtures keep these tests reproducible and separate from campaign AI behaviour.

On the frozen build159 source, all three control cases failed as expected and the
candidate passed 465 focused checks. The retained Original AI suite also passed
all six 90,000-frame race/mode profiles: repeated attacks, completed expansion
depots and rebuilding a destroyed producer, plus the existing wait/attack/save
lifecycle checks. Run it with
`python3 tests/run_ai_retained159.py --data /path/to/owned/core-mpqs`; its receipt
is `validation/ai-retained159.json`.
