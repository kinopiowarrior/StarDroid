# Earlier community status/color reports

The earlier reports about hallucination lifetime displays and rescued-unit colors
were first rechecked against the immutable build92 native engine and then
against the final combined build93 engine and production Java HUD. Both fixes
are already present. This audit adds regression coverage; it does not change
either behavior.

`validation/reported-status93.json` records the native build actually tested.
The runner defaults to the current build93 sources for integration validation.

## Hallucinations

The harness casts the actual Hallucination spell on a Zealot, High Templar and
Marine. It checks two visible copies and the caster's 100-energy cost. It then
advances the simulation normally, without assigning the copies' removal timers.
At elapsed frames 0, 338, 675, 1013 and 1323, the native bridge returns lifetime
values of 135/135, 101/135, 67/135, 33/135 and 2/135. Each copy expires at frame
1350; saving midway and continuing after restoration preserves the timer and
rendered bar.

The test counts pixels drawn by the production world health-bar renderer and
captures the actual selected units in the world framebuffer. The bars shrink
through their lifetime. The classic segmented display retains its minimum
one-cell indicator near expiry; a narrow Marine bar consequently has equal
width at the final two sample points.

The Java test compiles the complete production `NativeHud`, uses the original
console art and fonts, and replays the native bridge values and actual native
wireframe pixels. It compares the visible lifetime readout with the expected
elapsed time, checks its bounds, and verifies all three race consoles at widths
640 and 1000. Both the baseline and final combined runs passed 11,985 HUD assertions.

## Rescue colors

A nearby human-controlled visitor drives the original `RescuePassive` order for
Hunter Killer, Raynor, Duke in Tank Mode and an ordinary Marine. The test checks
that control transfers while the original body and turret palette owners remain.
It also compares actual rendered sprite pixels, verifies save/load persistence,
and checks that ordinary non-rescue Give actions still adopt the recipient's
color.

## Reproduction and limits

Supply the original game archives externally and first generate the shared host
graphics shims with `tests/run_menu_recovery.py`. Then run:

```sh
python tests/run_reported_status93.py CORE_DIR STARCRAFT_MPQ
```

`--javac` and `--java` can select a host JDK. `--engine` selects prepared native
headers; those headers must match `native/runtime.cpp` and `native/save_state.h`.
`--skip-native-build` is only for an already-built matching executable.
The final report records the native binary, engine/UI source and caller-input
hashes, and verifies that sources and original archives remain unchanged during
the run.

This is desktop simulation and AWT-backed rendering, not a physical Android
device run. Portrait animation is replaced by a no-op in the focused HUD test;
the production HUD, wireframes, text, commands and console art are used. The
world fixture is the original Egression campaign terrain with triggers disabled
and friendly alliances to isolate the two reported behaviors. This audit adds
no imported or bundled maps. Extracted assets and visual captures stay under
ignored `build-native/reported-status93/` and are not redistributed.
