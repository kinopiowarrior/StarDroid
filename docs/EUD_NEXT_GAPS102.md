# Remaining EUD work after test102

Test102 extends shared memory adapters and their native consumers. It does not
replace a map's triggers, whitelist a map hash, or pretend unsupported writes
succeeded. The final Classic and Modern corpus reports remain the authority for
each original map's bounded result.

## Concrete boundaries reached by original maps

| Map | Current boundary | Next work |
| --- | --- | --- |
| EUD Bounce Ball II 0.8 | Write to `0x006CEFF8`, after its resource-HUD operation | Trace the 40 × 30 screen redraw tile array and actual renderer invalidation consumers; establish save/replay and viewer ownership. |
| EUD Sniper Sanctuary II | Write to `0x0059CC78` at frame 10, after its destructive unit reader | Trace the authored pointer calculation and identify the native field. This is 48 bytes before the CUnit array, so it cannot be admitted as a CUnit field. |
| Binggeul | Mutation of GRP pixel bytes, after clearing repulsion memory | Support validated mutable sprite data and renderer/cache effects rather than anonymous byte storage. |
| Universe | Invalid Wait behind a payload guard that matches an upstream 64-bit wireframe detector | Establish the intended client/data-layout contract before changing behavior; do not bypass the guard or loosen trigger bounds. |

The address and source evidence are documented in
[Bounce renderer state](EUD_BOUNCE_REDRAW102.md),
[unit readers/status](EUD_UNITS102.md), and
[GRP/payload investigation](EUD_GRP_INVESTIGATION102.md).
These diagnostics are not passing map-compatibility receipts.

336 Bound passes its new 1,200-frame Classic and Modern checks with movement,
saved continuation and replay. This establishes progress through its former unit
status boundary, not a completed winning playthrough.

## Broader limits

The runtime still does not execute arbitrary Windows x86, DLLs or native
callbacks. Documented camera, resource-HUD, archive and allocation adapters are
bounded portable contracts, not a complete Windows/Storm or Remastered emulator.

Other known limits include sight above 11, full capture-the-flag lifecycle,
automatic path-graph regeneration after terrain edits, arbitrary dialog widgets,
and some animation opcode combinations. Unexercised authored input remains
distinct from a diagnosed incompatibility. There is no defensible single
percentage for all EUD functionality from this finite test corpus.

The audio sweep now covers all 283 distinct available recordings in the
28-original corpus: 282 decode, and one empty malformed placeholder is safely
rejected. Missing files and truly invalid optional recordings are not invented
or treated as successful decodes. See [audio coverage](AUDIO_CORPUS102.md).
