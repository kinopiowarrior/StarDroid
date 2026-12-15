# Portable DAT requirements in build 95

Build 95 maps the classic requirement block at `0x00514178`–`0x0051521B`
and the five corresponding offset tables. These are virtual data addresses;
they never point into the host process. DWORD and masked halfword edits retain
their exact values in saved game state and the synchronization hash. A write
outside the known bytes fails. Unknown padding beyond an offset table is not
invented to satisfy a read.

Each command resolves its authored requirement offset and reads the current
program. A program whose offset and reachable words match the original table
uses the existing native implementation. A changed program uses the bounded
interpreter. Unit production, technology research, technology use, upgrades and
orders all consult this same path, so a changed button prerequisite affects
the actual command as well. Ownership, completion, disabled state, map
availability and the command's resource/supply handling remain native gates.

The interpreter handles unit identity, completed/any unit prerequisites,
attached add-ons, producer state, research, transport/hangar predicates,
hallucination permission, expansion requirements, OR alternatives with
implicit AND between groups, and upgrade-level sublists. Deliberately
impossible unit-identity operands evaluate false without indexing a player or
unit table. Invalid pointers, unknown opcodes and malformed lists fail
explicitly. Validation checks changed programs after a trigger pass and when
restoring a save, allowing an authored program to be assembled by several
actions before it becomes active.

## Validation

`tests/run_eud_requirements95.py --data /path/to/game-data` builds the real
native runtime. The fixture is original CC0 content. It changes the Marine's
producer from Barracks to Factory, then issues the real training command and
checks that production completes with exact replay and save continuation.
Direct checks cover all 566 stock offset entries, the four requirement edits
found in the unchanged Kerrigan EUD map, OR/AND grouping, upgrade-level blocks,
research, expansion, hallucinations and explicit malformed-data rejection.
Results and source/input hashes are recorded in
`validation/eud-requirements95.json`.

## Baseline provenance and extraction

Only the 5,392 bytes of `kRequireDat` were extracted from:

- Repository: `stardraft-editor/stardraft`
- Commit: `c3609230453b33349e8081f8383c3caa8d0d6e45`
- [Pinned source](https://github.com/stardraft-editor/stardraft/blob/c3609230453b33349e8081f8383c3caa8d0d6e45/src/data/dat_extras.inc)
- Source file SHA-256: `f059ff88447c7503c766a116003e418e390c1993f081895b8fdf2c45c9148abc`
- Extracted bytes SHA-256: `b1e916d9cb0c74bec678d3e953cb3415f29840eab6175b201995241710675a03`

The first 1,132 bytes contain five little-endian offset arrays with
228, 61, 44, 44 and 189 entries. The remaining 4,260 bytes contain the contiguous
requirement block, including its exact padding. Extraction parsed the decimal
byte initializer, checked the declared length, and retained every byte in
`native-engine/eud_requirement_data95.h`. No executable, game archive, graphics,
audio or other baseline table from that file is included.

The upstream source identifies these bytes as EUD Editor memory dumps and
attributes EUD Editor to LeeJungHun under the MIT license. The StarDraft source
is also MIT licensed. Opcode names and offset mappings were cross-checked with
[EUDTools reqwriter.js](https://github.com/Ar3sgice/eudtools/blob/master/Program/reqwriter.js)
and the
[StarDraft requirement reader](https://github.com/stardraft-editor/stardraft/blob/c3609230453b33349e8081f8383c3caa8d0d6e45/src/dat_extras.cpp).
The interpreter itself is a new implementation using native game predicates.
Control flow, producer-state predicates and hallucination handling were also
cross-checked against the independent
[aise DAT requirement evaluator](https://github.com/neivv/aise/blob/da4fed681dc09bda7a21c0051f60cdad98cc7226/src/datreq.rs).
The classic tech-use table's `FF0F` predicate refers to the current technology;
its exact baseline and both editor parsers agree that it consumes no argument.
That classic format takes precedence over aise's extended interpretation of
that opcode. Unknown opcodes are rejected rather than following aise's
permissive fallback.

## Third-party notices

MIT License

Copyright (c) 2019 LeeJungHun

Copyright (c) 2026 The StarDraft authors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
