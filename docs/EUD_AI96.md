# EUD AI bytecode compatibility

Training's real-map probe reached an unsupported read of `0x0068C104` after its
raw PTEx bootstrap was preserved. This is the imported `scripts/aiscript.bin`
pointer. `0x0068C108` is the corresponding `scripts/bwscript.bin` pointer.

The checksum-verified caller-owned 1.16.1.1 executable establishes these identities:
the loader at `0x0045B5F0` opens the filenames at `0x0050494C` and `0x00504934`,
then writes the allocated source buffers at `0x0045B69F` and `0x0045B757`.
The byte/word/dword readers at `0x0045AFF0`, `0x0045B010`, and `0x0045B030` select
the appropriate buffer by the running script's expansion flag.
The executable is inspected only; it is neither executed nor distributed.
See [the exact reference provenance](EUD_RETAIL_PROBES96.md).
The independently maintained [EUD Book](https://armoha.github.io/eud-book/)
also identifies both pointer globals.

## Implemented behavior

| Retail global | Virtual source | Native consumer |
| --- | --- | --- |
| `0x0068C104` | `0x74000000`, actual imported AIScript bytes | Original AI index and bytecode |
| `0x0068C108` | `0x74100000`, actual imported BWScript bytes | Expansion AI index and bytecode |

Aligned reads and masked writes use sparse, exact dword overlays. Imported bytes
remain immutable and are already included in the saved asset identity. Neither
arena exposes invented memory beyond its imported file; the last aligned dword
has fixed zero padding. A replacement pointer may target a bounded CHK string
or trigger payload outside replacement pools. The source must contain a valid
bounded AI index and in-range entry points at the end of the owner's trigger pass.

The native AI interpreter's index lookups and operand reads use the same source.
EUD edits therefore affect running bytecode, including script replacements with
the identifiers of shared-vision and location builtins. The existing immediate,
exact-location builtin implementation remains available only when that builtin's
short original script is unchanged. Ordinary non-EUD campaigns use their original
imported vectors and existing builtin behavior.

Both pointers and the byte overlays participate in schema-9 saves and lockstep
hashes. Save validation uses the candidate's immutable originals before committing
to the live game. Restoring a save does not mutate the imported files.

## Validation and limits

`tests/create_eud_ai96.py` creates an original CC0 fixture with small replacement
scripts. `tests/native_eud_ai96.cpp` checks actual source reads, native edited
operands, masked writes, builtin replacement, rejected bounds, unsupported opcode
reporting, saved continuation, and deterministic replay. The test runner writes
its measured result to `validation/eud-ai96.json`; fixture intent alone is not a
passing result.

This feature exposes script bytes, not machine code. It does not expand the
existing AI opcode implementation or claim frame-perfect classic AI behavior.
Actual Training gameplay and all other maps are reported separately from the
focused fixture.
