# StarDroid 1.8.12

Fixes the oversized Classic panel that puts a giant bolt and horizontal rail
across the multiplayer connection screen.

The original gateway artwork occupies 340x234 logical pixels. The renderer now
draws recognized 2x/4x copies at that same size, without changing the original
1x artwork or HD/Carbot replacements. No reimport is required.

This correction is restricted to the connection screen's gateway image. The
rest of the application and native libraries are unchanged from 1.8.11. Saves,
profiles and multiplayer compatibility are retained.

Source history shows that this panel-rendering path already existed in the
uploaded 1.8.8 source; the later hover fixes did not change it. Previous checks
missed oversized Classic static artwork. New tests compare the full panel and
other menu renders with the previous build, rather than checking only clipping
or button hitboxes.

Original demo and 1.16.1 files provide the geometry reference; 2x/4x replicas
exercise the failure. The exact user import and physical phone rendering have
not been verified. See VALIDATION.md for evidence and scope.
