# Raw Flingy movement bytes

Test105 accepts all byte values in the 209-entry classic Flingy movement-control
table at `0x006C9858`. This is a real byte field. Packed arithmetic can borrow
through an adjacent entry: Bounce Ball subtracts `0x200` from `0x02020100`,
producing `0x0201FF00`, before later work restores or changes the table.

The native movement functions already distinguish values 0, 1 and 2 from the
remaining values. Values 3–255 take the generic acceleration branch; they are
not changed to mode 2 or ignored. Unit, projectile and standalone Flingy
creation capture the current raw byte. Later table edits do not rewrite that
captured byte. The new save validation retains the full byte range, and EUD
multiplayer hashes include the captured unit and projectile movement values.

The change also repairs a separate speed-refresh mismatch. Retail `0x454310`
uses the current units.dat Flingy selection and its movement-control byte to
choose the refresh path. Values 0 and 1 refresh speed, acceleration and turn
rate from that DAT selection. Other values call the iscript-speed helper,
which updates speed only when the unit's captured movement byte is exactly 2.
Using the captured byte alone selected the wrong path after an EUD DAT edit.
Ordinary games keep their existing refresh path.

## Evidence and validation

`tests/eud_movement105_reference.json` pins 17 instruction witnesses from the
provided 1.16.1 executable. They cover raw capture, the two-stage refresh gate,
acceleration/default dispatch, halt distance, turn rate, path handling and
target prediction. `tests/inspect_eud_movement105.py` verifies the executable
hash and each witness. The executable is not redistributed or executed.

`tests/run_eud_movement105.py` checks:

- All 209 entries, all 256 values, masks, neighboring bytes and strict table bounds.
- The original packed subtraction and restoration through real EUD memory dispatch.
- Actual native acceleration branches for every movement byte.
- Current-DAT versus captured-byte refresh, including changed units.dat Flingy selection.
- An original CC0 map that creates six units with modes 0, 1, 2, 3, 128 and 255.
- Actual movement orders, save continuation, exact replay and both human viewpoints
  under Classic and Modern timing.
- Raw standalone Flingy creation, movement, save restoration and synchronization.
- Retained native memory-adapter checks with ASan/UBSan; the historical rejection
  expectation for mode 3 is intentionally updated to raw-byte acceptance.

No save schema fields are added. Raw DAT overlays and captured movement fields
already existed; accepted values and the refresh consumer are corrected.

## Original map status

With the movement change alone, the unchanged Bounce Ball archive passes its
former Flingy write under both timing profiles. It next reaches writes to
live CUnit repulsion fields (`+0x14C`), including address `0x006283E4`.
That subsequent memory-field work is tracked separately. The focused probe
does not establish a complete Bounce Ball playthrough.
