# Unit names and research cards, build 92

The audit checks all 228 classic unit-type entries, including the beacons, flag beacons, flag and crystal powerups, mineral fields, gas resources, unused types, and normal units/buildings. The existing loader and HUD already carry custom names for the full range; there is no special beacon/powerup exclusion to remove.

A custom name is a scenario unit-type setting. Its UNIS/UNIx use-default byte must be zero, and its name index must refer to a map string. A nonzero default byte ignores the custom name along with the other custom stats. This follows the [author-tested UNIx reference](https://docs.scmjs.dev/chk/unix/). The audit does not add a per-instance Rename Unit trigger or EUD memory emulation.

The actual defect was upgrade-button visibility. The command-card builder deliberately retained an in-progress upgrade as a gray button. It now omits that upgrade from every producer owned by the researching player. Research technologies already used the global in-progress flag correctly; their behavior is regression-tested.

The building performing research or an upgrade now has a Cancel-only command card. Its progress panel remains visible, and both Escape/Cancel and the existing progress-chip cancellation work. Other players retain their own research choices. Cancel restores choices; completion removes finished technology/single-level upgrades and permits the next level of a multi-level upgrade when its requirements are met.

The production patch is `patches/native-ums-units92.patch`, touching only `web/sandbox.h`. No name data format, save format, or command opcode is added. Two older `native_upgrades.cpp` assertions were updated from gray-button expectations to absent-button expectations.

## Reproduction

After preparing the engine:

```sh
python3 tests/run_ums_units92.py --data /path/to/core-mpqs --java-home /path/to/jdk
```

The runner records before/after source hashes, native executable hashes, and outputs in `validation/ums-units92.json`. `--engine-dir` accepts an isolated prepared engine. Caller game archives remain read-only.

Coverage includes both UNIS and UNIx loading for all 228 entries; the native effective-name and Android index bridge; selected titles for 23 actual resource/beacon/powerup types; production Java HUD-name and command-label methods across all 228 entries; Unicode/color preservation and cache eviction; selected-title/cargo/command-tooltip call routes; live technology and upgrade start/cancel/completion across all three races; save/restore; the mixed Hatchery/Lair/Hive research family; and the retained multi-level upgrade matrix in ordinary and hero modes (54 completions per mode).

This proves the name path for every classic type. It does not make normally unselectable spell objects, turret subunits, or unused types selectable. Java rendering uses a recording shim, not physical Android hardware. Native game state and command execution are real production paths with caller-owned game archives.
