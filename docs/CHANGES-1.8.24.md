# StarDroid 1.8.24

- Removed Test optimizations and Lighting test from App Options and Video Options.
- Compatible GPU improvements run automatically, regardless of old test settings.
- Show FPS remains available in normal Video Options. Its saved setting is retained.
- The normal GPU rendering and Enhanced lighting & effects settings still work.

The former options combine star/terrain batching, bounded texture-upload reuse,
adaptive battlefield sampling at wide zoom, and reusable lighting fields. The
renderer retains capability and memory checks and its original fallback paths.
If an optional lighting-field shader is rejected, only that field variant is
disabled; ordinary GPU effects continue. If star batching is unavailable, the
renderer retains the existing cropped-star path.
The GPU heat, foliage, fog, terrain and HUD improvements from 1.8.23 remain.

Adaptive sampling reduces fine battlefield detail when far zoomed out; menus
and HUD retain their resolution. Shared lighting fields can soften local glows
and highlights. These are the same visual tradeoffs as the former enabled tests.

Game rules, AI, logical visibility, saves, replays and multiplayer compatibility
are unchanged. This update does not require another data import. Host regression
tests do not measure physical-phone FPS.
