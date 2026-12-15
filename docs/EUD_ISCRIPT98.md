# Mutable iscript compatibility in test98

The original 1.16.1 iscript allocation is available through the pointer at
`0x006D1200`. Its portable address is `0x75000000`. The imported bytes are kept
exactly as loaded from `scripts/iscript.bin`; the native compiled instruction
array is a separate representation and is never exposed as retail memory.

EUD writes modify a sparse, per-game allocation. Masked writes and destructive
read/restore sequences use the same bytes that native animation execution reads.
A write can extend that allocation to a bounded maximum of 1 MiB, including an
explicit zero-filled extension. Writing only the original final DWORD's alignment
padding does not extend the allocation. A zero mask does not allocate memory.
The file pointer can also select a bounded region of map string or trigger
memory, excluding regions repurposed as native object pools.

This is a common interpreter path, not a special case for a map. Modified scripts
execute the same native opcode effects as ordinary scripts: frames, image and
sprite creation, offsets, sound, movement, weapons, order signals, waits,
conditional branches, and call/return. There are 62 implemented effects among
the 69 recognized opcode values. `imguluselo`, `highsprol`, `uflunstable`, and
reserved values `0x0C`, `0x2D`, `0x3E`, `0x43` fail explicitly when consumed.
No machine code, forum executable, or host-process address is executed.

## Existing and newly created images

The immutable loader records the original byte position of each compiled
instruction. On first use after an edit, an existing image converts its compiled
cursor and return cursor to tagged byte positions. Its original header offset is
retained. This also preserves the source of gotos that the native loader had
optimized away. New images resolve their script IDs through the current edited
index, including IDs absent from the original catalogue.

Per-image raw mode persists if a map later restores every original byte. Script
changes do not turn tagged cursors back into native array indices. Movement
prediction uses a copied script state, and allocation resets the added image
fields when a pool slot is reused.

The retail animation setter consumes only the selected header WORD. It does not
interpret the SCPE signature or header type as runtime validation. The portable
raw path follows that behavior while checking the selected read's bounds.
Likewise, raw `wait 0` and `waitrand 0 0` wrap their byte countdown to 255.
The retained static reference inspection cites exact instructions from the
user-supplied 1.16.1 executable; the executable is read as data only.

## Bounds and persistence

Every raw opcode and operand fetch is bounded. Branch destinations are checked
when taken, so an unused invalid destination does not reject an otherwise valid
conditional instruction. Code cursors are limited to the retail 16-bit range;
execution that crosses that supported range is rejected. There is a 65,536
instruction budget per uninterrupted interpreter call and a 64-call depth limit
for recursive image creation. Empty random sound lists, reversed random ranges,
invalid source pointers, and unsupported opcodes produce explicit errors.

Schema11 saves contain the sparse allocation, source pointer and extent, plus
image raw mode, header, program cursor and return cursor. Candidate restoration
checks these before committing any live state. Original asset bytes contribute
to schema11 asset identity; schema10 and older identity rules are preserved.
Multiplayer hashes cover the allocation and live image execution state, using
physical pool traversal with stable logical image indices. The source allocation
and native global assets are not shared mutably between maps or restore candidates.

## Retained verification

- `tests/native_eud_iscript98.cpp` checks every imported DWORD, masked writes,
  native offset/order-signal effects, branches, calls and returns, waits, new
  script IDs, map-buffer relocation, zero-filled allocation, preserved raw mode,
  invalid snapshot rollback, malformed bytecode, recursive image limits, and
  partially allocated image pools.
- `tests/create_eud_iscript98.py` creates an original CC0 map whose actual
  triggers replace the catalogue and create units using the new native script.
  Baseline and mutable maps each receive save-continuation checks and 360 exact
  replay frames across three viewpoints (720 frames total).
- `tests/native_iscript_parity98.cpp` compares the compiled and raw execution
  paths over the complete normalized world state for 2,161 settings/defense
  frames, including movement, combat and deaths.
- `tests/inspect_iscript_reference98.py` retains 15 exact retail static witnesses.
- `tests/inspect_zombie_iscript_payload98.py` proves the original Zombie map writes
  a complete 40,480-byte replacement with 398 normal SCPE headers. Its successful
  1,200-frame probe is useful compatibility evidence; the full corpus receipt is
  the authority for further save/replay/movement coverage.

These checks do not imply universal EUD compatibility or physical Android-device
validation. The final JSON receipts record the precise source and input hashes.
