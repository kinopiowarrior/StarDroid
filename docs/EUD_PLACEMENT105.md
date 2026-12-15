# Placement nonprogress boundary

The native placement perimeter searches a cached spatial index, then calculates
its next candidate from the blocker's current sprite position and units.dat
dimensions. An EUD program can shrink the dimensions of a stationary preplaced
unit while its cached rectangle still has the old size. The resulting directed
step can be zero or backwards after the original eight-pixel alignment.

Test105 rejects that precise state with
`Unsupported unit placement: non-advancing collision search`, followed by the
direction (`right`, `up`, `left`, or `down`). The check occurs before changing
the candidate coordinates. Positive steps, collision predicates, cached bounds,
candidate order, terrain/reachability checks and normal placement failure remain
unchanged. There is no iteration cap, automatic DAT reinsertion, live-overlap
filter, or fabricated successful position. No save fields are added.

The unchanged original Bounce Ball map supplies a concrete example: an original
type47 unit at (752,6928) is inserted with cached bounds (740,6916)..(763,6939).
At frame 2 the map changes its DAT dimensions to (1,1)..(0,0). During the observed
frame 10 CreateUnit operation, a candidate rectangle (760,6920)..(791,6951)
finds the stale blocker and calculates a zero rightward step. This remains an
explicit compatibility boundary; the map is not claimed playable.

The supplied classic executable's pinned query at 0x4308A0 uses cached x/y
lists with limited live-edge checks for expanded searches. Placement at
0x49CDC0 uses current edges for all four skips. Those instructions support the
failure diagnosis, not an alternative collision policy. The executable is
inspected statically and is not executed or redistributed. A separate
[first-hand reproduction by Lanthanide](https://staredit.net/sc1db/file/4041/),
uploaded March 25, 2018, documents freezes after changing preplaced dimensions
and creating or moving units within small locations.

`tests/run_eud_placement105.py` generates CC0 fixtures and checks actual native
search rejection in all four directions, including after save/restore. Positive
ordinary UMS and EUD fixtures create colliding units using unchanged dimensions
or dimensions changed before creation, including growth and shrinkage. Their
native displacement, frame-zero and later saves, and observer replay are checked
under both timing profiles. `tests/inspect_eud_placement105.py` verifies seven
pinned retail spans against the caller's executable. The fixture checks do not
claim a full original-map playthrough or physical Android/radio testing.
