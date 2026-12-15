# Keys Movement: deferred reference comparison, test107

The obstructed multiplayer W case remains unresolved. No engine or map change
is justified by the current evidence. A demonstrated native divergence could
still admit a small shared fix; this case is not declared inherently outside
classic EUD support. Rewriting the map's mobile-grid algorithm would be a
separate map-repair feature outside the current compatibility target.

## New evidence

Original-game mapmakers reported the same failure family. In
[Vrael's June 2011 account, post 4](https://staredit.net/topic/13927/), he describes
aligning the grid center with intermediate Devourer grids before using the
final grid. [Lethal_Illusion's July 2009 explanation, post 4](https://staredit.net/topic/7833/)
identifies the first off-grid air unit and x-first selection order. These
firsthand accounts corroborate the observed offset mechanism; they are not a
retail trace of this exact Keys map. Their numerical lattice descriptions are
not used as an instruction-level specification.

Our retained trace places the first Devourer at `(239,320)` and the upper grid
unit at `x=240`. After the W branch gives away three left-column units, the
center is selected first. The inspected classic placement, selection and
expanded blocker rules agree with these local steps. This does not prove that
the original client reaches the same position under the same inputs. See
[the test106 investigation](EUD_KEYS_INVESTIGATION106.md).

## Reference capture still needed

Use unchanged `rB64dT6R-EUD Keys Movement 003.scx`, SHA-256
`682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813`.
The classic executable inspected previously has SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.

| Stage | Retained test106 observation | Compare in the original client |
| --- | --- | --- |
| Initial world | Six authored humans; P1 civilian `(176,320)`, idle P2 civilian `(256,320)` | Same roster, ownership, positions and idle peers |
| D input | Down/up at harness iterations 120/152 | Actual trigger-visible input frames |
| Blocked target | `(272,320)` becomes `(239,320)` at native frame 144; mover still `(224,320)` | Blocker, dimensions, path result and order timing |
| Resting point | `(239,320)` at native frame 148 | Exact position and movement state before W |
| W input | Down/up at iterations 320/352; center selected at frame 324 | Nine grid positions, query order, Give count and selected location |
| Ordinary control | Upward Move accepted at frame 361, overwritten by Always/Order at 362 | Accepted command versus surviving order and actual displacement |

Harness iterations and observed frames differ because of command batches and
trigger scheduling. Record actual trigger-visible input frames, client version,
speed, latency/turn setting and roster; wall-clock timing alone is insufficient.
Replacing humans with computers, moving the idle peer, removing the reset
trigger or snapping the civilian does not reproduce this case.

## Future implementation acceptance

1. Capture the exact obstructed sequence and find the first differing state,
   including path construction before the final W branch.
2. If a supported shared engine consumer differs, fix its general behavior and
   test that rule. Preserve the original map and triggers.
3. Require actual upward displacement from the original obstructed W branch,
   retained solo/unobstructed movement, saved continuation and exact replay.
   A path query or ordinary Move command alone is not acceptance.
4. If retail shows the same failure, document an authored-map limit. Optional
   map repair belongs in a separate feature; global snapping or query reordering
   must not silently replace compatibility behavior.
5. If another client layout or independent per-client EUD execution is required,
   document it as a separate future implementation backed by the capture.

This review adds no new compatibility pass or repeated native run. Historical
`validation/keys-trace106.json`, SHA-256
`ab330c09aa999b657b68f33d5c88399ab1d3684178c6c9fd2aca5810edb33459`,
retains `mapCompatibilityPassed:false`. Its successful solo/unobstructed controls
remain separate from the failed obstructed case.
