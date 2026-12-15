# EUD button callbacks in test96

The callbacks found in the uploaded Potatos and co-op maps are interpreted as named native operations. No x86 function is called, copied into executable memory, or treated as a host pointer. Unknown callbacks and out-of-range arguments still fail explicitly.

## Added native operations

| Retail identity | Native interpretation |
| --- | --- |
| `0x429450` / `0x423310` | Upgrade requirement / upgrade command |
| `0x429500` / `0x423350` | Research requirement / research command |
| `0x4294E0` / `0x4234D0` | Technology-use requirement / Stim Pack command |
| `0x428780`, `0x428730` | Drone cargo visibility, including burrow state |
| `0x4284B0`, `0x428480` | Generic worker cargo visibility |
| `0x423B70`, `0x423760` | Gather targeting / return cargo command |
| `0x4283C0` | Movement controls disappear while the selected group is burrowed |
| `0x428670`, `0x428640`, `0x428610`, `0x428310` | SCV movement/attack/stop versus halt-construction visibility |
| `0x428A10` | Terran basic-build menu availability |
| `0x429470` | Spider Mines availability and charge/use requirements |
| `0x4290F0`, `0x429070` / `0x4232B0`, `0x423290` | Burrow/unburrow visibility and native commands |
| `0x423EB0`, `0x423C50`, `0x423DD0` | Terran, Zerg and Protoss construction respectively |

Training cancellation (`0x423490`) preserves its authored queue index: slots0–4 and the retail last-queued sentinel254. The selected slot participates in the local UI command identity; native cancellation performs removal and resource refunds. Other indices are rejected as unsupported.

Upgrade and research controls disappear when another building owned by the same player has already started that upgrade or research. Completed technology/maxed upgrades also disappear. The native command stream retains resource charging, affordability checks and simulation-level order validation.

Construction callbacks preserve their explicit race-specific order until placement: `PlaceBuilding`, `DroneStartBuild` and `PlaceProtossBuilding`. This matters for authored cards that place a building of another race. Ordinary native construction buttons retain the existing target-race behavior.

Spider Mine requirements scan all selected units: a charged secondary Vulture enables the command when the active portrait has no charges. All-empty selections hide it; eligible but unresearched selections disable it. Burrow/unburrow conditions also preserve the retail mixed-group and transition-order rules.

The visible button position `0xFFFF` used by Potatos is an off-grid sentinel. The retail dialog walk leaves every remaining slot hidden while it waits for that position, so the adapter stops at a visible sentinel. A requirement-hidden sentinel advances normally. Other invalid slots remain rejected. Sentinels never index a UI array.

## Evidence

- [GPTP buttonsets.cpp, pinned ce321f0fa83174aee741b91f1b2eaec30300773e](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/interface/buttonsets.cpp): named callback identities and `updateButtonSet_Sub4591D0` dialog walk.
- Caller-supplied StarCraft 1.16.1 executable SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`: disassembly at `0x423C50`, `0x423DD0`, `0x423EB0` confirms the explicit construction orders; `0x428610`–`0x428A10` confirms the worker construction/cargo requirements.
- Original map live-memory captures show the actual uploaded-map BUTTON records. Focused controlled-memory tests are separate from those original-map runs.

## Validation and limits

`tests/run_eud_callbacks96.py` builds `native_eud_callbacks96.cpp` against caller-owned assets and an unchanged EUD map. The fixture tests native upgrade/research dispatch, mineral charging, global in-progress hiding and cancellation restoration, native Stim HP/timer effects, worker cargo/construction visibility, actual race-specific placement command packets, and sentinel behavior. The runner records all native source and input hashes and rejects changes during compilation or testing.

`tests/run_eud_stockbuttons96.py` separately validates the original table backing against the supplied executable and exercises the co-op Vulture alias through actual mine placement, charge consumption and save/restore. Other cancellation callbacks have not been broadly whitelisted; unrecognized callback identities remain explicit compatibility limits. These tests do not imply a completed original-map playthrough or physical Android validation.
