# Keys Movement boundary, test105

The current evidence does not justify changing shared placement or unit-selection rules. Test104 established four-direction movement in solo and unobstructed multiplayer under both timing profiles, while the retained six-human D-then-W sequence collides with an idle peer and leaves the civilian off-grid. The original trigger then selects its center instead of an upper grid point.

The retail instruction witnesses and pinned independent implementation references in [the complete test104 investigation](EUD_KEYS_INVESTIGATION104.md) support exact free placement, eight-pixel collision displacement and increasing-x spatial selection. They are static evidence, not a complete retail execution of the same input schedule. No map defect or full engine parity is claimed.

Test105 keeps `tests/run_keys_diagnostic105.py` and the same original map hash. The diagnostic runs the aligned branch traces, original interference sequence, solo D/W/A/S loop and unobstructed multiplayer A/W/D/S loop in both Classic and Modern timing. A successful diagnostic receipt reproduces the observations; its `mapCompatibilityPassed` remains false while the retained collision case fails.

There is no production patch for Keys. A concrete retail movement divergence or a matching successful original-client trace is required before altering collision handling or search order. This evidence requirement prevents a one-map workaround from changing other maps' trigger selection behavior.
