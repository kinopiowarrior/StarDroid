# StarDroid 1.7.6

Android version code 138. Install over 1.7.5; imports, settings and saves remain.

- Remastered splash artwork now fits inside the display without cropping.
  Empty space is black. Static artwork and animated transitions use the same
  framing, independent of the caption length.
- Splash text scrolls at half the previous speed, with three-second pauses
  before scrolling and after the last line. Timed pages allow the full caption
  to finish. Tap to advance remains available.
- Large unit group icons is now directly in Game Options > Video Options,
  for both Classic and Remastered. The existing preference is retained.

Patch imports already replace the previous patch. Direct MPQ, ZIP and RAR
imports share one canonical patch_rt.mpq. A successful import removes the old
backup; a failed or interrupted transaction restores the usable previous data.
This release verifies that behavior without changing the import format.

Only Java presentation code changes. Engine/replay137, Nearby137 and Room87
remain compatible with 1.7.5; save schema22 is unchanged. Native sources and all
six native libraries are verified against the previous build and reused.

Validation uses host rendering and import harnesses. Physical Android display
and lifecycle behavior still need device testing.
