# Authored command cards and unit panels in test97

This change addresses command-card failures in the unchanged Tank Defense Kai, Chinese Turret Defense and HeroCraft EUD maps, and the name-only unit panels authored by Wall Defense. Original-map startup probes and controlled native regressions are separate evidence; neither means a completed playthrough.

## Persistent stock button records

The exact verified 1.16.1 BUTTON bytes in `[0x515BE8,0x5187E8)` now accept masked writes, alongside the existing 250 BUTTONSET metadata records ending at `0x5193A0`. Writes are sparse canonical state backed by the original bytes. Restoring an original value removes its override. Every stock set that aliases an edited record sees the edit. Decoded rendering bytes are a derived cache, rebuilt by comparing the complete sparse state, including after save rewind.

The bounded capacity is 3,566 aligned words. Save schema 10 permits this full range; schemas 8/9 retain their metadata-only 750-word bounds. All changed cards still require valid slots, icons, bounded data pointers, and recognized native callback identities and arguments. Unsupported callbacks identify the exact set, entry, requirement/action identity and argument; executable addresses are never called.

## Native command adapters

The new adapters use the engine's ordinary command stream, costs, prerequisites, orders and cancellation/refunds. They include SCV repair and cargo/construction visibility, grounded/airborne building controls, addon placement, research/upgrade/addon cancellation, building morph, Archon merges, mixed-selection controls, tank siege controls, transport loading/unloading, linked-larva selection and tower attack targeting. An addon callback always enters addon placement, even if a map supplies an unusual target type; it cannot accidentally become ordinary unit training. Ghost Nuclear Strike, Medic Heal, unit morph and battery recharge also use their distinct verified native orders. Global research/upgrade-in-progress hiding remains in effect.

Tank Defense also inherits the original count for a custom High Templar card. Its missing merge row was found by decoding the inherited metadata, not only entries with explicit count overrides. The paired Archon requirement callbacks preserve the disabled one-unit presentation and separate multi-unit merge command. Chinese Turret Defense uses the native building-morph callback, whose real packet is opcode53.

A tower attack callback preserves its fixed TowerGuard/TowerAttack orders instead of issuing mobile attack-move. The variant participates in the displayed command token and clears when a new targeting command begins. Load/Unload distinguish grounded buildings from flying transports. Authored Select Larvae examines visible larvae linked to the selected parent in the original 128-pixel search area; it does not switch to the app's optional global-larva shortcut.

Worker build menus and production rows use the separate retail UI requirement interpreter: unavailable rows are hidden, missing prerequisites remain disabled, and a menu remains visible when its children are disabled. This does not change simulation action permission.

Zerg basic and advanced menus use their exact six- and five-target retail lists and hide for burrowed or multiple selections. The subunit-build condition rejects mixed producer types, searches past hidden producers, and preserves the first disabled or enabled result. Its action uses the ordinary target-free fighter packet, so each actual Carrier or Reaver selects and pays for its native Interceptor or Scarab. Construction, morph and nuclear-guidance cancellation retain their distinct packets and native refunds or link cleanup. The guarded cursor and building-placement cancellation callbacks only update local UI state. The verified `0x423180` single-return callback intentionally does nothing; this does not admit unknown callbacks as no-ops.

## Unit-information table

The first dword of a unit-information entry is preserved as mutable authored metadata. The verified retail refresh routine at `0x458120` chooses the entry from the selected unit type and calls its status/display fields directly; it does not use that first dword to change the selected unit's type. HeroCraft changes entry 91's ID to 76 while installing the standard unit callbacks in the adjacent fields. The ID edit does not alter the unit or spoof a type.

The known `0x424500` status and `0x425EE0` display pair supports a name-only panel. The latter hides the other retail dialogs and prints the unit's name. Native display therefore clears the wireframe bitmap, health and secondary stats, detail icons and build/cargo status, while preserving the actual name. Wall Defense uses this on beacon 195 and mineral-cluster 218. Unknown executable callbacks still fail explicitly.

## Evidence and scope

The caller-owned `StarCraft(1).exe` is inspected as bytes only. Its SHA256 is `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. It is never executed and is not bundled with the project.

Primary callback names and record layouts: [GPTP buttonsets.cpp](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/interface/buttonsets.cpp), [structures.h](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/SCBW/structures.h). Exact callback branches and command bytes were checked against the verified retail disassembly. Native behavior is exercised by `tests/run_eud_commands97.py`; `tests/audit_eud_callbacks97.py` separately inventories numeric identities in all 250 stock sets (896 rows including aliases, 554 distinct row addresses). Identity coverage is not an assertion that every argument or game state is covered.

The exact stock identity inventory grew from 23 requirement/22 action identities to 54/49, with 13 requirement and 11 action identities still unsupported. A set whose identities are recognized still needs state and argument testing. Remaining actions include distinct Carrier/Reaver attack, move and stop behavior, Suicide Attack, Nydus/flag placement, and replay controls; these are not collapsed into ordinary mobile-unit commands.

The portable scope is interpreted trigger payloads and verified mappings to native game operations. Arbitrary x86 machine code, executable callback replacement, DLL imports, Win32 calls and process patching are still unsupported. Recognizing another native function identity requires a verified semantic adapter and regression; copying or executing a map's machine code is not a compatibility implementation.
