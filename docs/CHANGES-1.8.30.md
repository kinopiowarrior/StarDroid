# StarDroid 1.8.30

Map-authored command buttons now use the exact clicked button for touch and
mouse input. Poker Defense's Hero Mixer reuses M for a purchase and its page
button, and G for two purchases. Previously, a tap could activate the first
matching hotkey instead of the selected row.

The existing native page/purchase actions, token costs and map requirements are
unchanged. Keyboard hotkeys retain their previous behavior; this change makes
pointer input independent of duplicate hotkeys. Disabled-button hints, observer
guards, replay guards and native stale-command validation remain in place.

Tested all four Hero Mixer pages and all 23 purchases in Poker Defense 7.1.4 and
7.1.7, including exact token costs using controlled test fixtures. See
[validation](archive/VALIDATION.md) for scope and limitations. EUD compatibility remains
partial.

All native libraries are unchanged from 1.8.29. Saves, replay engine and
multiplayer protocols remain unchanged. Install over the existing app without
uninstalling or clearing data. Weave remains the only bundled map.

Known limitation: repeated purchases can leave unfinished hidden training
allocations, despite granting the correct visible hero and spending the correct
tokens. This was reproduced in both tested map versions. Retail parity is not
established; it remains outside this pointer-only fix.
