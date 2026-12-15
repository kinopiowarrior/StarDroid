# Returned Drone selection, build 92

Canceling ordinary Drone-built structures morphs the same unit object back into a Drone, so their selection already survives. Extractors differ: cancellation restores the original geyser and creates a new Drone. The old HUD selection remained attached to that geyser.

`patches/native-cancel-selection92.patch` adds an explicit cancellation replacement callback from the successful Extractor return path to the local UI. It replaces the exact selected/control-group member with the returned Drone's ID, preserving other members and order. It does not search for nearby workers. Other-player cancellation and spectator inspection do not rewrite the local view; normal destruction does not invoke this callback. Simulation control groups and command streams are unchanged.

The construction progress chip now sends the existing Cancel Building command; previously it sent Cancel Queue, which refuses unfinished buildings. Escape and the command-grid Cancel button continue to use their existing commands. Morphing a completed Zerg building remains governed by the existing cancellation rules.

Run after preparing the engine:

```sh
python3 tests/run_cancel_selection92.py --data /path/to/core-mpqs
```

`--engine-dir` accepts an isolated prepared engine. `validation/cancel-selection92.json` records source hashes, binary hash and results. Tests use actual Drone construction commands for Hatcheries and Extractors, all three cancel routes, exact returned selection, unrelated nearby Drone/control-group preservation, refunds, the next Move command, save/restore, remote/unselected/spectator boundaries, ordinary destruction, mixed visual selection, and Lair morph cancellation restoring the existing Hatchery. They do not claim physical Android touch or rendering coverage.
