# StarDroid 1.6.5

Install this update over the previous release. Existing imports, settings and saves remain compatible; no graphics re-import is needed.

- **Zoomed-out rendering:** avoid drawing extra output pixels when the logical view already covers the display. The one-times output still uses full-color Remastered artwork. Skip HD detail hidden behind the fixed console while preserving camera and selection coordinates.
- **Animated menus and campaign artwork:** retain each animation’s decoder and frame buffers across worker tasks instead of repeatedly opening and decoding the same video. ARM64 builds also use the pinned codec’s baseline Neon routines.
- **Portraits:** keep the last valid HD frame during idle/talking changes. A newly selected portrait uses its normal monitor/loading appearance instead of flashing Classic artwork. Classic portraits are decoded only when needed; missing or unusable HD artwork can still fall back.
- **Widescreen frontend:** extend Remastered backgrounds around centered controls in menus, briefings, story screens and results. Gameplay controls keep their existing layout.
- **Cloaked units:** visible owned cloaks retain translucent, team-colored artwork. Cloaking and decloaking end at the same half-opacity as Classic rendering; enemy detection boundaries remain intact.

The Android package is version code **131**, for ARM64 and x86-64. Engine/replay 123, Nearby 123, Room 86 and save schema 22 remain unchanged. The archive-staging fix and earlier import support are retained.

## Validation scope

Current reports are listed in [VALIDATION.md](archive/VALIDATION.md) and `NATIVE-BUILD.json`. Host tests cover the changed rendering, input, animation lifetime and UI paths. Unchanged corpus results remain historical evidence linked by explicit source-equivalence checks; they are not described as fresh complete reruns.

The full-renderer host comparison used the same scene and physical display size. Lower CPU time is better:

| View and effects | 1.6.4 mean ms | 1.6.5 mean ms | 1.6.4 p95 ms | 1.6.5 p95 ms | p95 change |
| --- | ---: | ---: | ---: | ---: | ---: |
| Normal, off | 54.17 | 49.33 | 64.46 | 51.82 | −19.6% |
| Normal, on | 79.81 | 79.18 | 83.31 | 91.12 | +9.4% |
| Zoomed out, off | 107.22 | 91.66 | 112.55 | 97.29 | −13.6% |
| Zoomed out, on | 158.49 | 126.44 | 174.18 | 132.00 | −24.2% |

Zoomed-out output uses 75% fewer pixels. Displayed images match an independent four-sample box-filter reference; world and input state are unchanged. Normal view with effects enabled had nearly unchanged average time but a 9.4% worse p95 in this run, within the test’s predeclared 10% guard. This is not a claim that every rendering case is faster.

The real-menu host comparison matched all 990 layer images exactly, with zero decoder reopens or new frame bitmaps during steady playback. Summed decoder CPU time fell by about 96% in both tested menus. This measures the same imported clips on the host; it is not a phone-FPS result.

Host timings are comparisons of the same test scenes, not phone frame-rate promises. The ARM64 codec is cross-compiled and checked for baseline Neon dispatch and unsupported instructions; this environment does not execute ARM code or test a physical Android device. Original game data and private signing keys are not included.
