# Retained movement byte and memory-card projection

The CUnit+`0x94` memory view now uses the existing canonical per-unit card
projection for retained death-animation records. A normal Ghost therefore
continues to report card1. The dead-unit HUD policy still returns blank card228.
Live-unit projection and ordinary UI behavior keep the existing rules; this
does not add arbitrary per-unit buttonset replacement or new saved storage.

The high byte at CUnit+`0x97` is the native movement state. Test105 accepts its
known values0..35 only while the actual allocated unit is in the native dead
list. The low three bytes, including card and cloak count, must remain unchanged.
Death updates continue animating and recycling the unit without running the
movement state machine. New unit creation resets movement state to Init.
The existing unit save field is retained and the dead-record lockstep hash
includes the byte. No save schema or native allocation behavior changes.

The original Sniper Sanctuary II writes the retained Ghost word from
`0x0C0000E4` to `0x0A000001` at frame53. The incorrect low-word228 came from using
the blank HUD projection as memory. After correcting that view, the actual
authored change is CheckIllegal12 to Dormant10 on the retained record.

References include the [BWAPI movement enum](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/Path.h)
(retrieved blob`adf7b840e04f48610651fafa39c007901044c6c0`), the pinned GPTP
Die handler and teippi lifecycle references recorded in
`tests/eud_deadmovement105_reference.json`. Retail byte witnesses verify
movement initialization at`0x0049EEE8`, canonical card restoration at
`0x004A022B`, StopUnit at`0x004EB290`, StopFlingy at`0x004957A0`, and the retained
death lifecycle. The executable is inspected, never executed or redistributed.

`tests/run_eud_deadmovement105.py` checks all256 byte candidates, ordinary/live
and retained-memory/dead-HUD projections, neighbor and free-slot rejection,
actual mapped writes and destructive readers, native death completion,
save/hash/replay behavior and slot-reuse initialization. Original CC0 authored
fixtures run under both timing profiles and human viewpoints. An unchanged
original-map probe records subsequent boundaries separately from feature-test
success; it does not claim a complete playthrough.
