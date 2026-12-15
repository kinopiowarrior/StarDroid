# StarDroid 1.1.1 UMS test104

This continues the delivered test103 source. EUD support remains partial.
The changes implement shared engine behavior, with no map-name/hash exceptions
or replacement triggers.

## Changes

- The eight classic pause-allowance bytes at `0x58D718` now control actual
  multiplayer pause acceptance. Ordered Pause/Resume commands freeze simulation
  while transport turns continue, so another player can resume. Duplicate pause
  requests and Resume do not spend another allowance. EUD multiplayer menus use
  this shared state. App background suspension remains a separate transport
  operation; ordinary games and solo menu behavior retain their existing paths.
- The image remapping table at `0x669A40` retains all raw byte values, including
  temporary encoded writes. Rendering supports the eight defined selectors
  (none, five existing blends, red and green). Each image captures its selector
  when created; later DAT edits affect later images. Unsupported selectors still
  fail when consumed. See [palette behavior](EUD_PALETTE104.md).
- Save schema 17 preserves pause allowances, shared pause state and captured
  image selectors. Older saves receive pause defaults and recover image selectors
  from their restored DAT values. The reader retains schemas 1–16; fresh
  migration coverage uses genuine test102/schema15 and test103/schema16 saves.
  See [migration checks](EUD_MIGRATION104.md).

## Keys Movement findings

All four directions work in solo and in an unobstructed multiplayer loop under
both Classic and Modern timing. The original obstructed multiplayer sequence
remains reproducible: an idle second player stops P1 at x=239, off the map's
eight-pixel grid, after which the original W trigger selects its center point.
No key mapping, engine placement rule or original map was changed. The retained
multiplayer profile still reports that failure; solo and unobstructed checks are
reported separately. See [Keys investigation](EUD_KEYS_INVESTIGATION104.md).

## Installation and validation

Install `StarDroid-1.1.1-UMS-test104.apk` over test103. The signing identity is
preserved. Use test104 on every multiplayer device; StarDroid replay recordings
require their matching engine. ARM64 and x86-64 are included. Test maps remain a
separate ZIP, with every previously delivered map preserved byte-for-byte.

Current results are indexed by `validation/ums-release104.json`. The original-map
matrix uses the same original archives and retains every required passing mode
from test103. [Classic results](EUD_CORPUS_RESULTS104.md) and
[Modern results](EUD_CORPUS_RESULTS_MODERN104.md) distinguish full bounded
profiles, independently passing modes and remaining failures.

All 68 previously passing test103 modes remain passing. The complete matrix
passes 54 modes in Classic and 16 in Modern (70 total), checking 118 human
viewpoints and 113,406 exact replay frames. Full bounded profiles pass for
18 of 28 Classic inputs and 5 of 12 Modern inputs; the timing sets overlap.
The two new passing modes are Keys solo, one per timing profile. No additional
full-map compatibility profile is claimed.

Native tests cover rendering, real movement freeze/resume, saved continuation,
exact replay and older saves. Java tests exercise the actual RoomMatch barrier
and delayed-packet routing. These are host tests, not a physical-phone or
two-phone radio test. Bounded checks do not establish winning map playthroughs.
Historical reports retain their original scope and are not automatically
promoted to test104 results.

## Remaining work

Bounce Ball passes its old pause-memory blocker, then reaches an unsupported
Flingy movement-control value. Random Hero Modern passes its old image-remapping
write, then reads unsupported mouse capture state. Sniper's disconnect-timer
writes need a real player-drop subsystem. Full newer-client layouts, arbitrary
world-sprite pixels, custom dialogs/native callbacks, Windows machine code/DLLs,
terrain path rebuilding, complete capture-the-flag behavior and other listed
EUD gaps remain unfinished. See [current boundaries](EUD_NEXT_GAPS104.md).
