# Keys Movement investigation, test103

The original `EUD Keys Movement 003.scx` archive remains unchanged
(SHA-256 `682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813`).
Its CHK contains 101 ordinary triggers; the directional branches are directly
readable rather than hidden behind a compiled payload.

For player 1, the branches create nine Devourers (unit ID62) for player 8 at
location7, Give Units to neutral, center location1 on a remaining player8
Devourer, and remove both owners' grid units. The difference is the Give Units
count:

| Key | Zero-based trigger index | Given to neutral |
|---|---:|---:|
| A | 11 | 1 |
| D | 17 | 7 |
| S | 38 | 4 |
| W | 48 | 3 |

Triggers12–16,18–22,39–43 and49–53 apply the same pattern for the other five
human players. The labels are also present in the original STR section. For
player1 the initial source rectangle is `(96,240)` to `(256,400)` and the
civilian's destination rectangle is `(144,288)` to `(208,352)`.

This narrows the next investigation to generic creation placement, Give Units
candidate order, and Move Location candidate selection. Both native actions
currently enumerate `find_units`, and Devourer creation uses
`place_completed_unit`. The historical test102 W key reaches and consumes the
authored branch. This static inspection does **not** prove which native step
first diverges from retail, and no placement rule, enumeration rule, map trigger,
or key value was changed in this pass.

A next diagnostic should trace all nine placements and selected IDs after each
original Give/Move Location action, then compare them with retail's matching
spatial lookup and collision-placement procedures. No passing upward-movement
result is claimed here.
