# Build95 original AI transport controls

The unchanged EUD relay map invokes the stock `PSUP` and `EnTr` scripts. Build94 stopped PSUP at opcode43, `transports_off`; a longer original-map run subsequently exposed EnTr opcode85. Build95 implements43/44 as owner-specific transport controls and85/86 as actual load/unload orders.

## Source basis

- [PyMS AIBIN.py, bfc5d3aad0b5614a5aff72c223f8efa00afddfa4](https://github.com/poiuyqwert/PyMS/blob/bfc5d3aad0b5614a5aff72c223f8efa00afddfa4/PyMS/FileFormats/AIBIN.py): opcode numbers and zero-argument layouts.
- [BWAPI Check_Transports.cpp, d727fed68558c506163048ea889131d8cbb33915](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWScriptEmulator/Check_Transports.cpp):43 sets `CONTROLLER_TRANSPORTS_OFF`;44 clears the same flag.
- [PyMS HelpContent.py, bfc5d3aad0b5614a5aff72c223f8efa00afddfa4](https://github.com/poiuyqwert/PyMS/blob/bfc5d3aad0b5614a5aff72c223f8efa00afddfa4/PyMS/PyAI/HelpContent.py): transport disabling also includes Observer production. Its description of44 includes retail quotas; those quotas are not asserted here.

- [BWAPI Enter_Transport.cpp, d727fed68558c506163048ea889131d8cbb33915](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWScriptEmulator/Enter_Transport.cpp):85 selects cargo in the script rectangle and orders it toward the nearest own non-Bunker transport with room;86 orders units in the rectangle to unload.

## Native integration

The flag stops the existing automatic transport request, recruitment and load/drop managers. It also blocks AI Dropship, Shuttle and Observer production, including requests that predate the disabling instruction. Overlords retain their supply role. Already queued production and explicit player commands remain valid.

Disabling clears the AI's lift reservations in every town without issuing Stop, unloading or replacing unit orders. Reenabling permits the ordinary manager to recruit eligible idle transports again; an explicit Move remains ineligible. This reservation policy is a native projection designed to avoid stale AI plans overriding later player commands. It is not claimed to reproduce closed-source retail cancellation details.

The native transport system remains demand-driven, using its existing reachable-region checks, paid prerequisites, load and landing logic, and bounded ship counts. This change does not claim exact retail transport quotas or scheduling. Unsupported AI instructions still stop their thread with a diagnostic; no general unknown-opcode bypass was added.

Original `EnTr`/`ExTr` scripts retain the complete authored CHK location and elevation filters through the same direct location dispatch used by EnBk. The nearest eligible ship may be outside the cargo rectangle. Workers are eligible passengers; other players' units and Bunkers are excluded from transport recruitment. Repeated preserved scripts account for already inbound cargo before allocating seats. Actual engine orders perform loading and unloading, including capacity, upgrade, terrain and landing checks. These are explicit scenario commands and are independent of the automatic-manager flag. They release conflicting native lift bookkeeping so the automatic manager does not restore a stale plan.

The numeric85/86 interpreter handlers also execute real engine orders. Like the existing embedded enter_bunker handler, their generic town context uses a320-pixel radius around the script position; full authored rectangles are retained for the original StarEdit EnTr/ExTr built-ins. No new saved state is required by85/86.

`transports_off95` is saved and included in the deterministic network hash. Schemas1–7 restore the enabled default. Snapshot/rewind/hash and independent build94 schema7 migration are covered by `validation/eud-save95.json`.

## Validation

Run:

```sh
python3 tests/run_ums_ai95.py --data /path/to/caller-game-data
```

The runner writes `validation/ums-ai95.json` with input/source/binary hashes, compiler commands and runtime output. It tests actual43/44 bytecode, player isolation, all-town reservation release, production demand, transport recruitment, explicit player movement and training, normal paid Shuttle production, and startup of the unchanged caller-owned PSUP script. It also tests numeric85/86, original EnTr/ExTr full-location selection, nearest outside-region own transport, worker loading, actual unloading, eight-seat reservations under repeated commands and exact save continuation.

The same run extracts the already-loaded caller script bytes for `tests/audit_ai95.py`. Its conservative control-flow walk follows both outcomes of conditional branches plus calls, expansion blocks and spawned threads. The audit covers19 stock scripts: the17 IDs found in116 action records aligned to actual2408-byte nodes in the decoded G4 arena, plus paired ExTr and ZSUP. These include PSUP/TSUP310 instructions each, PSUx/TSUx316 each, ZSUP275, ZSUx288, T12N115, the utility scripts and five shared-vision scripts. Counts of decoded records are not execution counts. All reachable opcodes have interpreter handlers after this change. This demonstrates decoding/dispatch coverage, not complete retail behavior or full map completion. Original EUD-map progression and replay results are separate reports maintained by the main EUD95 runner.

These are host-engine tests with caller-supplied game archives. They do not substitute for physical Android-device or complete human-playthrough testing.
