# Build 94 portrait camera navigation

Clicking or tapping the selected unit's portrait centers the camera on that unit. The camera uses the visible battlefield height and clamps to the map edges at every zoom level. Touch, mouse and the controller cursor use the same local camera command.

The target is the primary unit actually displayed in the portrait, including the single-larva preference in a mixed selection. Inspectable enemy and neutral units work too. The click preserves selection, orders, simulation state, replay recording and the multiplayer state hash. Camera navigation also works while paused and while viewing a replay.

Each portrait hit carries the complete unit identity, including its generation. A selection change, dying unit, transport boarding or loss of visibility invalidates an old press. A transmission or unit-ready announcement temporarily replaces the selected portrait and therefore has no selected-unit camera target. Hovering or holding the selected portrait displays a short camera hint without issuing an order.

Production changes are in `NativeHud.java`, `NativeSurface.java`, `CommandHover.java` and `native/runtime.cpp`. Native query 40 returns the current selected portrait identity; local command 36 validates that identity again and moves only the camera.

Run `tests/run_portrait94.py CORE_DIR STARCRAFT_MPQ --java-home JAVA_HOME` after preparing the original-art HUD adapter with `tests/run_reported_status93.py`. The native tests cover five zoom levels and three widths, primary selection, mixed larva selection, stale identities, visible enemy/neutral units, fog, loaded/dead/empty selections, pause, multiplayer hash, replay and save restore. The Java tests execute the production HUD, command-hover class and extracted desktop dispatch using the existing Android/AWT adapter, across all three original race consoles and four logical widths. They also check controller/touch routing and announcement suppression. Results are written to `validation/portrait94.json`; captures stay in the ignored build directory.

These tests do not claim physical Android touch, mouse or controller testing.
