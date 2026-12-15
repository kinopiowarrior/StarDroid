# Unit-information callbacks in test96

The three uploaded co-op maps replace the status and display callbacks for Floor Missile Trap (203) and Floor Gun Trap (209). The first write, `0x00519D28`, is the status field of entry 203 in the unit-information table at `0x005193A0`. Each of the 228 entries contains three dwords: unit ID, status callback and display callback.

The map changes the traps' original status/display identities (`0x00424520` / `0x00426EE0`) to the normal building pair (`0x00425180` / `0x00427890`). The native HUD previously hardcoded trap armor suppression. The new adapter maps this known display identity to the standard building panel, including actual armor data and the building-layout flag. The normal unit pair (`0x00424980` / `0x00426F50`) selects the unit layout. Native panel data is already rebuilt from live unit values on every refresh, satisfying the normal status callbacks' refresh behavior.

These values are virtual callback identities. They are never converted into a host function pointer or executed as x86 instructions. Reads expose the exact original table. Writes accept the verified normal unit/building callbacks or the original callback for that entry; unknown callbacks and changed unit-ID fields fail explicitly. Existing per-map DAT overlays retain the policies for save, replay and synchronization. Clean snapshot restore and subsequent maps restore original policy.

The original 684 dwords were independently checked against the user's uploaded retail 1.16.1.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Run `tests/check_unit_info96_reference.py StarCraft.exe` to repeat that byte comparison without executing the file. The source only retains the small virtual identity table; the executable is not part of the package.

Run `tests/run_eud_unit_info96.py --data CORE_DIRECTORY --map 'Training(PVE).scx'` for the native regression. It checks original table reads, real trap armor visibility, building/unit layouts, current HP refresh, unsupported callback rejection, synchronization, save rewind and new-map reset. `validation/eud-unit-info-reference96.json` records the separate retail-byte comparison.

Primary references:

- [EUD Book unit-information table](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/UnitInfomation.md): exact base, stride, count and field ordering.
- The independently verified retail executable's table entries and the uploaded maps' actual writes. For comparison, ordinary building entry 106 uses the same status/display pair requested by these maps; ordinary unit entry 0 uses the supported unit pair.

This adapter does not claim arbitrary custom executable callbacks or all specialized panel substitutions.
