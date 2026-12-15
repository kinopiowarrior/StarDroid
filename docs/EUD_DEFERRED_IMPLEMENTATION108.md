# EUD work retained after test108

The target remains broad, useful classic EUD compatibility through shared
engine behavior. An unresolved map is not automatically outside that target.
The original maps stay unchanged; a correction needs evidence of a missing or
incorrect client behavior, followed by actual gameplay and save/replay checks.

## Original maps still needing reference evidence

| Case | Current finding | Next acceptance evidence |
| --- | --- | --- |
| Keys Movement, obstructed multiplayer W | Input reaches the original triggers. The civilian stops at x=239, the mobile grid selects its center and the map overwrites an ordinary upward order. Inspected classic local rules agree. | Run the exact map, roster and input schedule in its expected original client. Find the first differing position, placement, selection or trigger state; then verify the unchanged W branch and saved/replayed continuation. |
| Bounce Ball | An authored size shrink leaves a stationary preplaced unit's cached search bounds larger than its live dimensions. Placement encounters it and computes a zero skip. Inspected classic consumers permit this combination. | Capture a successful original-client run, including the size write, cached bounds and placement result. Change a shared consumer only after locating a concrete divergence. |
| Universe | The wireframe probe leaves a guard clear; its payload then passes an out-of-range Current Player value to Wait. The classic destination overlaps unrelated unit state. | Identify the expected client/layout and intended successful guard branch. This remains insufficient evidence to claim a particular 64-bit layout is required. |

See the retained [Keys specification](EUD_KEYS_DEFERRED107.md),
[Bounce investigation](EUD_BOUNCE107.md) and
[Universe diagnosis](EUD_UNIVERSE106.md). Test108 does not change these cases.
Sniper Sanctuary now has a bounded safe-route acceptance and a distinct
[combat-loss diagnosis](EUD_SNIPER108.md); complete map wins remain untested.

## Graphics ownership boundary

The classic GRP loader adds the resident allocation base to pointer words for
declared frames only. A nonempty undeclared frame's word is subsequently
consumed as an absolute pointer. Decoding that word as an offset into the
original file would produce invented behavior, even if the resulting bytes
happen to form valid image data.

Test108 therefore ships only two confirmed hit-test corrections. It retains
the earlier bounded empty-frame handling, where the pixel pointer is not read.
Support for additional nonempty frames requires a demonstrated resident pointer
target, explicit ownership and lifetime rules, and real rendering/selection
tests after save and replay. The NukeHit frame1792 investigation is negative
reference evidence, not a supported regression map. See
[the detailed graphics evidence](EUD_GRAPHICS108.md).

## Larger features outside this cycle

| Future feature | Required scope before implementation |
| --- | --- |
| Newer graphics/client memory layouts | Identify a specific layout, translate its pointers/tables/resources, and validate actual consumers across unchanged maps with save/replay. |
| Independent per-client EUD execution | Define local versus synchronized state and events; exercise independently controlled viewpoints, save/replay and reconnect. |
| Arbitrary custom dialogs and native callbacks | Define a bounded control API, input dispatch and lifecycle; test interaction from an original map. |
| Arbitrary graphics pointers and allocation edits | Establish real pointer targets and object/free-list lifetime rules before accepting writes; verify effects, cleanup and restored state. |
| Windows machine code and DLL execution | Specify a separate instruction/ABI/system-call environment and evaluate its usefulness against representative maps. |
| Optional map repair | Keep repaired map identity, changes and acceptance separate from compatibility with the original map. |

Other command packets remain unsupported unless explicitly implemented; the
three new packets do not imply every eudplib command helper works. Additional
unit/game fields and animation/effect combinations can be added when a map
demonstrates a useful bounded consumer. Raw timer writes intentionally do not
simulate a spell cast or eagerly update every derived cache.

Raw terrain writes update live terrain and local queries, without rebuilding
the separate path-region graph. A future rebuild API needs demonstrated client
behavior or an explicitly separate new feature.

Complete winning playthroughs, physical Android controls and multi-phone radio
testing remain open. Historical corpus and text reports retain their original
scope. The [test106 limits](EUD_NEXT_GAPS106.md) still apply except where the
test108 guide explicitly extends them.
