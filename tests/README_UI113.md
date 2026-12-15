# Test113 HUD and pointer regressions

`run_ui113.py` executes the actual `NativeHud`, `NativeArt`, message/zoom helpers and extracted `NativeSurface` input methods. It loads artwork and validated original fonts from the caller's own MPQs. The Android drawing/input adapter uses AWT and records the JNI command boundary; it is not a physical device test.

Covered behavior:

- Complete campaign transmissions and multiline custom text at 100%, 125% and 150%, at logical widths 640, 853 and 1040; visible first/speaker and final lines.
- Briefing speaker/final-line pixels and automatic scroll endpoints across all three race layouts; gameplay UI size does not clip these independent briefing text boxes.
- Centered proportional selector arrows and Battlecruiser tooltip prerequisites at 150%.
- Opaque console art across all races and widescreen joins, scaled command grid, resources (including EUD relocation), minimap bars and buttons block world input.
- Touch, mouse, controller and EUD held-click gestures cannot finish behind UI.
- Native UI masks convert logical rectangles correctly at 0.5×, 1×, 2× and 3× zoom and avoid redundant frame updates.
- Actual Java/native framebuffer dimensions match input coordinates at 3×, including the narrow 213×160 world raster.
- Both zoom directions obey the global lock for touch pinches, mouse wheel and controller. Save/preferences/menu wiring is also checked against production source.

`run_ui_occlusion113.py` builds the full native runtime and exercises real pointer events against original CC0 fixtures. A selection rectangle can cross a covered unit while both endpoints and the pointer path remain visible. The covered unit is excluded by the local mask, as are covered units reached by desktop double-click, touch double-tap and touch radius. Group recall remains unchanged. The mask does not alter simulation bytes or lockstep hashes, can be refreshed after restore, and is accepted during replay inspection.

Example (replace the local tool paths):

```sh
python3 tests/run_ui113.py --data /path/to/game-data --extractor /path/to/extract-interface --java-home /path/to/jdk17 --json-jar /path/to/json.jar
python3 tests/run_ui_occlusion113.py --data /path/to/game-data --compile-lock /path/to/native-compile.lock
```

Use the existing `tests/extract_interface46.cpp` to build the asset extractor. Caller artwork, installation metadata, executable binaries and captures stay in the ignored `build-native` directory. Reports bind source/input hashes and must be rerun after any bound source changes. Historical tests and reports are retained unchanged.
