# Native location-action operand widths — test105

MoveLocation (trigger action 38) and MoveUnit (39) now consume their location operands at the widths used by classic StarCraft. Raw action records and EUD decoding remain unchanged.

| Operand | Native consumption |
| --- | --- |
| MoveLocation source | Low byte; zero is an inert action; 1–255 selects that source location. |
| MoveLocation destination | Full DWORD; only 1–255 is accepted. High bytes are not discarded. |
| MoveUnit source | Low byte; zero is an inert action; 1–255 selects that source location. |
| MoveUnit destination | First test the full DWORD for zero; otherwise consume its low byte. Nonzero low bytes select locations 1–255. |

A nonzero MoveUnit destination DWORD with low byte zero wraps to retail index 255, outside the supported location ID range 1–255. It remains explicitly unsupported and fails before changing any unit. It is not treated as Anywhere. DoodadState (42), which shares a host implementation branch with MoveUnit, retains its full-width source. SetDeathsX location fields remain full 32-bit masks.

The change corrects an observed authored consumer in original Bounce Ball: 953 executing MoveLocation/MoveUnit actions in frames 512–530 used source `0xFFFFFF40`. Retail reads that source as location 64 (Anywhere), while the previous full-DWORD guard silently skipped it. The patch changes neither the map nor its action storage.

## Proof

`tests/inspect_location_reference105.py` checks five SHA-pinned instruction spans against the caller-owned retail executable without executing it. They establish action dispatch, both source-byte loads, MoveLocation's separate full-width destination checks, and MoveUnit's nonzero-DWORD check followed by a byte load/decrement. The reference specification is `tests/eud_location105_reference.json`.

`tests/run_location105.py` compares actual native action execution with canonical ordinary operands, including source locations 1/64/255 and padded high bytes, both destination contracts, zero cases, and atomic unsupported-boundary rejection. A real Floor Gun Trap checks that DoodadState remains unchanged. Two new original CC0 UMS/EUD maps move a real Terran Beacon, update location rectangles, and verify native pixels, saved continuation before and after the actions, and replay under both interfaces, viewers and turn timings. The EUD fixture also proves that the raw source record and a full SetDeathsX mask remain intact.

Focused receipts are `validation/location105.json` and `validation/location-retail-reference105.json`. Original-map controls and continuity are independently reported by the corpus gate; these tests are not a full winning playthrough or a physical Android test.
