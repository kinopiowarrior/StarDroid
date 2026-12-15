# Authored training and Templar merges

Build108 extends the existing per-owner classic command buffer by three commonly authored packets. It runs the ordinary native action consumers and keeps the existing all-owner validation, publication boundary, save state, hashes and replay regeneration. No new save fields or external network opcodes are introduced.

| Packet | Bytes | Consumer |
| --- | --- | --- |
| TrainUnit | `1f`, little-endian unit WORD | `read_action_train` / `action_train` |
| MergeArchon | `2a` | `morph_archon_impl(owner, false)` |
| MergeDarkArchon | `5a` | `morph_archon_impl(owner, true)` |

Train accepts unit IDs0–227. None228, larger IDs and truncated packets reject the complete staged batch before any owner changes resources, units or selection. Valid commands retain native refusal rules: wrong producer/owner, unavailable resources/supply, full queue and insufficient eligible Templars do not invent a successful action. Classic Select may inspect a foreign first unit; subsequent units must be owned and multi-selectable.

## Primary authoring references

The exact three packet contracts agree in the original eudplib and its maintained fork:

- [phu54321/eudplib qgc.py at54b15c0](https://github.com/phu54321/eudplib/blob/54b15c04964624a67121b0264d37b45279af2f56/eudplib/eudlib/qgcf/qgc.py): `QueueGameCommand_TrainUnit`, `QueueGameCommand_MergeArchon`, `QueueGameCommand_MergeDarkArchon`.
- [armoha/eudplib qgc.py at979f2fb](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/qgc/qgc.py): the same packet IDs and lengths.

This does not claim compatibility with every QGC helper. Other packets still fail at the existing explicit unsupported-opcode boundary.

## Selection admission correction

Testing mixed own/enemy Templar selections found a shared native consumer discrepancy, predating this extension: `action_select` and `action_shift_select` admitted foreign units after the first accepted unit. A merge then issued temporary merge orders to both owners. The correction is in selection admission, shared by ordinary and authored commands; the merge handler is unchanged.

The caller-owned1.16.1 executable SHA256 is pinned in `tests/eud_commands108_reference.json`. The inspector verifies these byte witnesses without bundling executable files:

- `AddToPlayerSelection` at`0x0049AF80`: with accepted selection count zero, permits a foreign unit for inspection; for subsequent units calls the multi-select check and compares CUnit owner at`+0x4c` with command user`0x512678` (`0x49AF97–0x49AFB4`).
- Select at`0x004C2750` resolves generation-bearing WORD IDs, rejects dead/hidden/duplicate units, calls that helper, and increments the accepted count only on success (`0x4C27FA–0x4C2810`). Invalid leading IDs therefore do not consume the first-unit exception.
- ShiftSelect rejects raw packet count plus existing selection count above12 before resolving IDs (`0x4C25DA–0x4C25E8`); this existing guard remains unchanged. ShiftSelect at`0x004C2560` implements the same empty-selection exception and additional-unit owner check inline (`0x4C2690–0x4C26AA`).
- Selection iteration at`0x0049A850` filters dead units, not ownership. MergeArchon`0x004C0E90` and MergeDarkArchon`0x004C0CD0` check the first selected unit's technology eligibility before pairing same-type selected units. Foreign-first plus owned-later selection is possible, but the first-unit ownership check rejects the merge.

The address names are corroborated by [Teippi1.16.1 offsets at05c006c](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets_funcs_1161.h); its [selection implementation](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/selection.cpp) calls the original admission helper. Teippi's replacement ShiftSelect has a stricter empty-selection rule, so this change follows the pinned retail instructions instead.

## Verification

`tests/run_eud_commands108.py` builds a current-version harness and records all local C/C++ sources, fixture generators, input archives, binary and commands. `tests/native_eud_commands108.cpp` retains the105 command tests in a new current-build wrapper and adds actual training/merge completion, ordinary and authored selection admission, rejection/atomicity, both timing profiles, solo and two-human views, pending and in-progress checkpoints and exact-frame replay.

The original CC0 positive map `eud108-production-authored.scx` publishes Select/Train/Select/Archon/Select/DarkArchon from actual right-pointer input. With no input it publishes nothing. Its inert helper and copied105 helper fixtures are test-only. Original user maps are never modified. This bounded fixture does not establish complete playthrough compatibility for unrelated maps.
