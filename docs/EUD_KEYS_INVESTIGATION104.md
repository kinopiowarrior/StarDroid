# Keys Movement investigation, test104

Upward input works in the original `EUD Keys Movement 003.scx` when the mobile
grid remains aligned: all four directions pass bounded solo and unobstructed
multiplayer checks under both Classic and Modern timing. The original
six-human D-then-W interference scenario still fails after colliding with an
idle second player. No shared engine divergence was established that would
justify a placement or selection change. There is no production patch, map
rewrite, key remapping, or blanket map-compatibility claim.

The original archive SHA-256 remains
`682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813`.
All native experiments use the supplied 1.16.1 MPQs. The four action sequences
below are read from the original CHK, executed unchanged, and independently
rewound to the same initial world before each diagnostic branch.

## Trace at the initial aligned position

At frame 120, the player 1 civilian is at `(176,320)`. Creating nine Devourers
produces the expected 48-pixel grid. Spatial queries enumerate these positions:

`(128,368), (128,320), (128,272), (176,272), (176,368), (176,320),
(224,272), (224,320), (224,368)`.

| Key | Original trigger index | Give count | Selected location center |
|---|---:|---:|---|
| A | 11 | 1 | `(128,320)` |
| D | 17 | 7 | `(224,320)` |
| S | 38 | 4 | `(176,368)` |
| W | 48 | 3 | `(176,272)` |

All four branches create nine live Devourers, transfer the encoded count,
select the correct cardinal grid point, and remove the grid units. This rules
out a permanently reversed W key or a universally wrong Give/Move Location
ordering.

## Trace after the original rightward input

The existing compatibility input sequence is preserved: D is held at frames
120–152; W is held at frames 320–352. At frame 320 the civilian is `(239,320)`.
The original W branch now creates and queries this grid:

`(192,368), (192,320), (192,272), (239,320), (240,272), (240,368),
(288,272), (288,320), (288,368)`.

Before W, the civilian still has an authored order destination `(272,320)`, but
its pathing move target is `(239,320)`. An idle player 2 civilian is immediately
to its right at `(256,320)`. Both civilian footprints extend eight pixels to
each horizontal side, so their centers are 17 pixels apart. The terrain admits
both `(239,320)` and `(240,320)`; this is a unit obstruction, not a terrain wall.
This observation belongs to the six-human compatibility profile with other
human peers idle. It does not establish the same outcome for a solo lobby or
actively controlled peers.

The initial Devourer stays at the requested point `(239,320)`. Collision
displacement places subsequent grid units on the eight-pixel placement lattice.
Giving three units removes the left column. The remaining center at x=239 is
left of the upper unit at x=240, so Move Location selects `(239,320)`. The
civilian receives no upward destination. Both D/W input and release commands
are observed; rightward displacement succeeds and upward displacement fails.
The diagnostic intentionally reports `compatibilityPassed: false`.

The placement cause is now directly observed. It remains possible that an
upstream movement/timing difference puts the civilian at a position that a
retail run would not reach under exactly the same input schedule. The trace
alone does not establish full retail movement parity or prove that the original
map itself is defective.

## Supplemental actual movement checks

The retained interference case is not replaced or relabeled. Two separate
920-frame sessions use ordinary key input against the unchanged original map:

| Lobby and input order | Actual phase endpoints | Classic | Modern |
|---|---|---|---|
| Solo D, W, A, S | `(176,320) → (272,320) → (272,224) → (176,224) → (176,320)` | All four pass | All four pass |
| Six humans, unobstructed A, W, D, S | `(176,320) → (80,320) → (80,224) → (176,224) → (176,320)` | All four pass | All four pass |

Each phase presses its key at frame 120, 320, 520, or 720 and releases it
32 frames later. Every leg travels 96 pixels in the requested direction.
The test observes the shared held/released input, the authored Move-order
target on the requested side (allowing up to eight pixels of perpendicular
placement snapping), and same-direction displacement while that target is
active. The civilian retains its identity throughout. These checks establish
actual upward movement outside the off-grid collision case; they do not prove
a full map playthrough, replay parity, or multi-device networking.

Across both timing profiles the report contains 8,282 checks: two retained
interference runs of 443 checks and four successful clean runs of 1,849 checks.
The report keeps `mapCompatibilityPassed: false`, because the original
six-human interference case remains a failed compatibility gate.

## Reference comparison

The inspected retail executable has SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
Only hashes of bounded instruction spans are retained in
`tests/eud_keys104_reference.json`; no game executable is distributed.

- `GetFittingPosition` at `0x0049D3E0` returns the requested x/y unchanged when
  the initial point is free (`0x0049D52F`). Its collision search at `0x0049CDC0`
  rounds perimeter bounds with `AND 0xfffffff8`, with `+7` for upper bounds.
- `FindUnitInLocation` at `0x004C7380` delegates to the first matching spatial
  result. The rectangle search at `0x004308A0` emits candidates by increasing
  x-index (`0x00430A90`).
- [Teippi's 1.16.1 function offsets](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets_funcs_1161.h)
  identify the two retail entry points.
- [Teippi's position search](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/possearch.hpp)
  and [unit insertion](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unitsearch.cpp)
  also use left-coordinate ordering and insert equal coordinates at the lower
  bound, consistent with the aligned trace.

These are static retail instruction checks plus independent source comparison,
not execution of the original Windows game. They support preserving the
placement and selection rules until a contrary retail trace exists. Snapping
the first unit unconditionally or selecting a higher-x unit for W would change
shared trigger behavior without evidence.

## Reproduction

`tests/run_keys_diagnostic104.py --data CORE --map ORIGINAL_MAP` compiles under
`compile104.lock` using `-O0`, validates the original map hash, runs the aligned
branches, unchanged D/W interference timing, and separate solo/clean-loop
movement checks under both timing profiles. It writes
`validation/keys-diagnostic104.json`. Its passing result means all these
specific observations were reproduced; it does not admit the failed required
multiplayer profile. It checks source/input stability
and records the compiled binary and input hashes.

`tests/inspect_keys_reference104.py --exe ORIGINAL_EXE` verifies the referenced
retail executable and instruction-span hashes. The original-map corpus remains
the compatibility gate; it must retain the failed upward result. No separately
authored map is substituted for this original map.
