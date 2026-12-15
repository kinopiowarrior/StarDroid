# Campaign command buttons — test114

Stock command cards now remove options forbidden by the current scenario. Allowed options with unmet research, structure, or selection prerequisites remain grey.

The fix covers Stim, Siege Mode, Archon/Dark Archon merges, fighter ammunition, Nydus exits, unavailable Lurker Aspect, and Nuclear Strike when missile production is forbidden and no missile is ready. Existing unit, research and upgrade limits continue to apply. A supplied nuclear missile and Tank Mode remain usable. Explicit EUD-authored buttons retain their own conditions.

Validation loaded all64 original campaign maps, checked initial player-owned unit cards and ordinary producer/caster cards under each map’s actual restrictions, and verified Dark Archon visibility in every mission. The early Brood War Protoss maps expprotoss02–06 hide Dark Archon Meld; later maps07–08 show it.

Focused fixtures also check allowed-but-grey states, a valid two-Templar merge, dynamic restriction changes, supplied missiles, return-to-tank mode, and EUD button preservation.

Result: 20834 checks; 7581 actual command-card builds;64 missions.

This is targeted command-card coverage, not full mission playthroughs or physical-device testing. The all-mission scan verifies forbidden options are absent; representative allowed-state checks and per-mission Dark Archon checks guard against blanket hiding.

Reproduce:

```sh
python3 tests/run_campaign_buttons114.py --data /path/to/core-data --campaign-data /path/to/campaign-archives
```

Core data must contain `StarDat.mpq`, `BrooDat.mpq`, and `patch_rt.mpq`; campaign data must contain `StarCraft.mpq` and `BroodWar.mpq`. Game archives remain caller-owned and are not included.
