# Common authored gameplay commands — test110

The classic per-owner command buffer now supports 28 additional standard gameplay packets. Each is decoded into the existing ordinary native action handler. This extends the same shared contract for all maps; no map names, unit names or trigger addresses select special behavior.

| Packet (hex) | Total bytes | Native operation |
| --- | ---: | --- |
| 0c | 8 | Build, addon, land or Nydus exit through the authored build order |
| 0d | 3 | Shared vision |
| 0e | 5 | Packed alliances |
| 18, 19 | 1 | Cancel construction / morph |
| 1b, 1c | 1 | Carrier / Reaver stop |
| 1e | 2 | Return cargo |
| 20 | 3 | Cancel production queue slot |
| 21, 22 | 2 | Cloak / decloak |
| 23 | 3 | Unit morph |
| 25, 26 | 2 | Unsiege / siege |
| 27 | 1 | Train Interceptor or Scarab |
| 28 | 2 | Unload all |
| 29 | 3 | Unload one classic unit ID |
| 2c, 2d | 2 | Burrow / unburrow |
| 2e | 1 | Cancel nuclear launch |
| 2f | 5 | Lift off |
| 30 | 2 | Research technology |
| 31 | 1 | Cancel research |
| 32 | 2 | Upgrade |
| 33, 34 | 1 | Cancel upgrade / addon |
| 35 | 3 | Building morph |
| 36 | 1 | Stim packs |

The twelve already-supported packets remain available, for 40 total opcode shapes. Packet lengths, technology/upgrade indices, production types and build-order indices are validated for every active owner before any packet changes selection, resources, units or RNG. Native permission checks still decide whether a valid command can execute: a wrong owner, unavailable technology, missing resources, full queue or invalid producer is a normal refusal.

No new state is stored. The existing per-owner bytes, publication count, simulation dispatch cadence, save schema, synchronization hashes and replay regeneration are retained. Native command state and real effects remain saved and hashed by their existing consumers.

## Shared ownership correction

Classic selection permits inspecting a foreign first unit. The existing nuclear-cancel handler did not recheck ownership before unlinking the selected Ghost and missile. It now requires the command owner to own the Ghost, like the other gameplay handlers. This correction applies to ordinary controls and authored commands.

## Primary references

- [BWAPI packed command structures](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/OrderTypes.h), content blob `f9d35df7d6a37dca648fe9de4ef68b0baf7dd2e1`, checked November 1, 2026. These define the standard packet IDs, field widths and padding.
- [BWAPI command constructors](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/OrderTypes.cpp), including race-specific build orders and CancelTrain's last-slot byte.
- [eudplib command queue API](https://github.com/armoha/eudplib/blob/main/src/eudplib/qgc/qgc.py), checked November 1, 2026. Generic QueueGameCommand publishes bytes through `0x654880` and `0x654aa0`, with capacity at `0x57f0d8`.

These additions use eudplib's generic byte queue. They are not all named eudplib convenience functions.

## Tests and limits

`tests/run_eud_commands110.py` builds the actual native engine and retains earlier command acceptance. New checks cover packet truncation and enum rejection, all-owner validation before mutation, ordinary/authored native-effect parity, the foreign-launch ownership case, and the original CC0 `eud110-gameplay-authored.scx` scenario.

That scene uses actual right/left pointer input to publish fighter training, stim, burrow/unburrow, cloak/decloak, upgrade/cancellation, stop, alliance and vision packets. The harness checks real completed fighters and mode changes; omitted input produces no fighters. Pending and in-progress save continuation and exact-frame replay are checked with both timing profiles and solo/network cadence and both human viewpoints.

General client/provider operations remain outside this command extension. In particular PauseGame, RestartGame, UseCheat, LeaveGame and MinimapPing are not newly admitted. The native ping handler discards its coordinates, so accepting its packet alone would not implement a visible ping. The queued Resume contract remains its previous bounded behavior. No original community map or physical Android playthrough is certified by these focused command tests.

Queued Pause is deferred because it exposes an ordering gap, not because its packet is unknown: map-derived commands run after recorded external input. If a queued Pause stops at frame N, a later external Resume is recorded at the same simulation frame N. Current replay consumes both recorded inputs before regenerating the derived queue, reversing Resume and Pause. Supporting that case requires an explicit provider-turn/replay phase contract and associated migration tests. The parser therefore continues to reject it rather than accepting a packet whose replay behavior is wrong.
