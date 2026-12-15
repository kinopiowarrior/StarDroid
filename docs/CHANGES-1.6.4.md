# StarDroid 1.6.4

Android version code: **130**.

- Improved Remastered drawing under memory pressure. If a new allocation fails, the renderer preserves unrelated HD pixels already drawn instead of discarding the whole HD layer.
- Reduced temporary allocation when decoding sprite frames. Lighting layers are requested when the draw uses them; shadows and selection circles avoid unnecessary material decoding.
- Faster drawing for fully opaque terrain, with viewport-sized buffer allocation. Memory bounds, fog, transparency and classic drawing remain enforced.
- Improved sprite-cache replacement and fallback handling so an optional lighting-layer failure can keep the base HD image.
- Stabilized drawing order for sprites at the same depth, so memory allocation cannot change which one appears on top.
- Renamed the import count to **sprite animation types**. **999** is the full supported sprite-type catalog. Animation frames are counted separately; it is not a unit count or animation-frame limit.
- Retained the 1.6.3 Android cache-path import fix, existing graphics packs, saves, settings and gameplay behavior.

Install over the existing app. You do not need to import the graphics pack again.

The reported phone flicker was not reproduced during ordinary host rendering. Fault injection did reproduce loss of the HD layer on allocation failure and verifies the corrected path. Asset and animation-frame pixels are checked exactly. Scene comparisons use an independent old-renderer reference with stable pool ordering, because the deliberate overlap-order fix can differ from the old heap-address order. Validation also checks unchanged game state and comparable whole-renderer timings. Host timings are not a phone frame-rate promise, and physical-device performance remains untested.
