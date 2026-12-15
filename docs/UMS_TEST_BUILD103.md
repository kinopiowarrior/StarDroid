# StarDroid 1.1.1 UMS test103

This continues the uploaded test102 source. EUD support remains partial.
The changes implement shared memory and engine behavior; no map-name/hash
exceptions or replacement triggers were added.

## Changes

- Mutable wireframe GRP line tables and compressed pixel bytes now feed the
  actual bounded decoder and renderer. Pixel-only edits invalidate cached
  frames, including when loading a saved game. This covers the three classic
  wireframe allocations, not arbitrary world-sprite allocations or the newer
  64-bit wireframe layout. See [GRP behavior](EUD_GRP103.md).
- The 1,200-byte screen redraw mask has bounded memory access, save/hash state
  and actual terrain-cache invalidation. The existing renderer paints the
  entire screen. Pending flags clear at deterministic simulation boundaries,
  not at device-dependent display refreshes. This is a portable rendering
  contract, not exact Windows dirty-rectangle scheduling. See
  [redraw behavior](EUD_REDRAW103.md).
- EUD sight ranges now extend through 32 tiles, including the range 12 used by
  God Tower Defense. Existing 0..11 visibility remains unchanged in the parity
  test. Higher ranges still fail explicitly. See [sight behavior](EUD_SIGHT103.md).
- The original five damage-type records are writable and affect actual HP
  damage. The layout and unsigned multiplication were checked against the
  supplied classic executable and GitHub references. See
  [damage behavior](EUD_DAMAGE103.md).

- Render image modifier 16 (hallucination) using each original tileset's
  `shift.pcx` palette, including flipped and clipped sprites. Only the actual
  table selector is supported. See [hallucination rendering](EUD_HALLUCINATION103.md).
- Align large STR/STRx program loading and saving at the existing 64 MiB scenario
  limit. The total saved-game budget stays 64 MiB. This fixes the separate 32 MiB
  checkpoint restriction encountered by Binggeul. See
  [allocation bounds](EUD_ALLOCATION103.md).

Binggeul now passes its bounded Classic and Modern profiles: actual movement,
save continuation, exact replay through its 1,888-frame authored defeat, and
six human viewpoints of 1,200 frames each with matching state. This is not a
completed winning playthrough.

## Installation

Install `StarDroid-1.1.1-UMS-test103.apk` over test102. The signing identity is
preserved. Use test103 on every multiplayer device. Save schema 16 retains
readers for older schemas; replay recordings require the matching engine.
Both ARM64 and x86-64 are included. The test maps remain a separate ZIP.

## Validation and limits

Current-run results are recorded in `validation/ums-release103.json` and the
individual test103 reports. Historical test102 reports remain historical evidence,
not a claim that those tests were rerun on test103.

All 62 previously passing test102 corpus modes remain passing. The final
Classic run passes 18 of 28 bounded map profiles (53 modes); the Modern run
passes 5 of 12 profiles (15 modes). The timing sets overlap. Together they
verify 110,206 replay frames and 118 human viewpoints. See
[Classic results](EUD_CORPUS_RESULTS103.md) and
[Modern results](EUD_CORPUS_RESULTS_MODERN103.md).

Original-map checks preserve the uploaded map bytes. Passing smoke, input,
save and replay checks do not establish a completed winning playthrough.
No physical Android or two-phone radio test is claimed.

Arbitrary Windows machine code/DLLs, native callbacks, arbitrary dialog
widgets, complete capture-the-flag behavior, automatic movement-path rebuilding
after terrain edits, and full newer-client graphics layouts remain unfinished.
Keys Movement's upward behavior and Sniper Sanctuary's additional memory
boundary are not fixed by this iteration. Final original-map boundaries are
listed in the test103 corpus results and [remaining gaps](EUD_NEXT_GAPS103.md).
