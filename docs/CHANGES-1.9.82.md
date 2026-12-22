# StarDroid 1.9.82

Build 263 improves camera controls. Install the APK over 1.9.81 or the zoom test build to keep your imported files, saves and preferences.

## Camera controls

- Pinch over a building to keep it between your fingers. Slow pinches preserve small movements that previously added up to visible drift.
- Lift one finger and put it back while holding the other on the screen. The next pinch continues from the current zoom level.
- Zooming out near the right or bottom edge stops at the map boundary without an extra jump. The camera still stays inside the map.
- The mouse wheel zooms around the pointer. Two-finger panning and your existing zoom limits still work.
- Resizing the view preserves the time already counted toward the next game step.

Thanks to [nl-saw](https://github.com/nl-saw) for the original pinch, finger-lift and mouse wheel fixes in [pull request #35](https://github.com/kinopiowarrior/StarDroid/pull/35).

## Verification

The camera and zoom tests passed 182,669 checks on Linux. A simulated 50-step pinch from 1× to 2× ended with zero drift on both axes in the 640 × 480 test. Other checks covered five display sizes, map corners, lifting and replacing a finger, zoom limits and panning with pinch zoom disabled.

The tests ran the Android gesture code with simulated input and map boundaries. They did not exercise a physical touchscreen or render frames on a phone.

Build 263 uses the same six native libraries as 1.9.81. All 1,042 native input hashes matched. The save format and multiplayer version are unchanged.

[Run the tests](BUILDING.md#test-camera-zoom) · [Previous update](CHANGES-1.9.81.md)
