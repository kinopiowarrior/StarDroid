# Explicit player trigger selectors in test99

Concrete player selectors and Current Player now resolve their named owner even
when that slot is closed or defeated. This applies to the shared trigger player
resolver, including Create, Give, Command and Bring. Group selectors still
filter active playable participants; All Players retains its existing inclusion
of neutral owners P9–P12.

The original 1.16.1 Create handler dispatches explicit owners directly, checks
only that the requested player is below eight, and then enters unit creation.
Its group routes separately enumerate active slots. Give's unit predicate
compares the unit's owner directly; its destination accepts owners below twelve.
Current Player follows the same direct routes after reading the current-player
register. These distinctions are verified against the pinned executable as
static data by `tests/inspect_eud_owners99.py`; the executable is never run.

Create still rejects requested P9–P12 owners, matching its separate retail
eight-player check. Resource creation still remaps a valid requested owner to
neutral after that check. Giving existing units to P9–P12, querying those owners,
and the separate nonstandard map-owner representation remain unchanged. No
arbitrary writes to unused CUnit slots have been admitted.

Personal Wall Defense exposed the issue: its original program creates a
Valkyrie for P5, gives it to P11, then edits the allocated unit through its CUnit
address. Closing P5 incorrectly suppressed creation before the raw write. The
fix changes shared selector semantics; it does not identify this map or bypass
its trigger instructions. Final whole-map results are reported separately.

The original CC0 scenarios from `tests/create_eud_owners99.py` exercise ordinary
UMS actions and a recorded EUD chain with closed-player creation, Command/Bring
conditions, Give to P11, a live CUnit target edit, and a changed Current Player.
The focused native suite also checks defeated slots, inactive-group exclusion,
neutral owners, invalid selectors, ordinary movement, saved continuation and
every replay frame in both timing profiles. Current Player expands only over
the engine's existing twelve native player slots, so an out-of-range current
owner cannot create an out-of-range native owner.
