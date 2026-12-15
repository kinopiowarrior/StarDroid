# Animation effects in test99

Test99 extends the same shared animation interpreter used by imported scripts
and map-authored iscript replacements. It now implements **67 of 69 recognized
opcode effects**. This is an opcode inventory, not a claim that every combination
of bytecode, image state and native memory write has been validated.

The added effects are:

- `imguluselo` creates an image below the running image using its selected LO
  offset. Both LO image operations include the running image's own offset,
  horizontal flip, and signed-byte coordinate wrap.
- `highsprol` creates a sprite at the running image's map position plus signed
  coordinate operands. The original handler uses **parent elevation minus one**,
  despite the opcode's historical name. `lowsprul` uses elevation one.
- Reserved opcodes `0x0C`, `0x3E` and `0x43` consume no operands and continue.
  The original 1.16.1 dispatch table points these entries directly at the next
  opcode fetch. They are documented no-ops, not ignored unknown instructions.

Signed coordinate consumption is also corrected for `lowsprul`, `spruluselo`,
`sprul` and `grdsprol`. Image additions wrap their stored coordinates as signed
bytes; sprite elevations wrap as unsigned bytes. Movement-prediction execution
still consumes instructions without creating these visual effects.

The imported compiled instruction representation and all operand lengths are
unchanged. Conversion occurs when the native effect consumes an operand. This
keeps existing saved asset signatures and compiled cursor positions compatible.

## Remaining opcode gaps

`uflunstable` creates an independent moving flingy through a separate native
pool, with random motion and a lifetime. A static sprite, projectile or unit
substitute would not reproduce it. That pool/lifecycle is not implemented here.

Opcode `0x2D` clears original cursor-animation state. Its historical reserved
name does not make it a no-op. The port's cursor marker is currently drawn by a
separate local UI path; this effect remains explicit unsupported behavior until
the corresponding cursor-state contract exists.

Unknown opcode values, malformed operands and the two unsupported effects
continue to produce explicit errors. The existing fetch, recursion and
instruction bounds remain in force.

## Evidence

`tests/inspect_iscript_reference99.py` checks 33 exact instruction/table witnesses
in the pinned caller-supplied 1.16.1 executable. It reads that executable as data
and never runs it. The witnesses include the real reserved-opcode dispatch,
relative image ordering, offset sign/width, LO flip and elevation behavior.

`tests/native_eud_iscript99.cpp` exercises both compiled and raw effects, compares
normalized complete world state, checks saved continuation, verifies no-op
prediction, and rejects invalid arguments. It also runs the complete retained
test98 mutable-iscript suite, including actual map-trigger replacement and 720
exact replay frames. Temporary synthetic asset instructions used by focused
tests are never installed in production assets or community maps.

The final `validation/eud-iscript99.json` and
`validation/iscript-reference99.json` receipts are authoritative for current
source hashes and outcomes. The separate full-world animation differential is
owned by `tests/run_iscript_parity99.py`.
