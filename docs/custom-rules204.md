# Trusted custom rules, API 1

Hero Mode uses the same match setting and recruit buttons as earlier releases. Its recruitment now goes through the compiled registry in `native/rules/compiled_rules204.h`.

## Supported hooks

| Hook | When it runs | Contract |
| --- | --- | --- |
| Activation | Before installing content or applying a rule | Derive enablement from synchronized match settings. The legacy Hero Mode flag selects rule ID 1, revision 1. |
| Content installation | During match setup, including replay startup | Apply deterministic changes to the match's own game data. The Hero Mode table sets the costs and training times of its existing heroes. |
| Training permission | After the engine's ordinary producer, queue and map checks | Return a decision for a unit claimed by the active rule. Other units follow the existing engine rules. The Hero Mode decision enforces prerequisites, producer eligibility and the per-player limit. |
| Logical command | When a player issues a rule-owned recruitment command | Validate the API, rule ID, revision, operation and unit. API 1 operation 1 means recruit. It compiles to the existing Train opcode and unit ID. Multiplayer and replay playback validate and execute that same action. |

## Adding a compiled rule

1. Register a `rule_hooks::Definition` with a unique ID, a positive revision and the supported API. The compiler rejects duplicate rule IDs and missing callbacks. Two active rules claiming the same unit are rejected.
2. Declare content, its activation setting, read-only permission checks and the command mapping. Keep execution deterministic across viewpoints. Reuse synchronized engine fields for mutable state. The example stores recruitment in the ordinary production queue.
3. Bind the rule identity to match setup, saves and replay setup. The Hero Mode flag has always identified revision 1, so its existing formats encode the complete identity. Current Android room offers also carry the API and active ID/revision pair in `customRules`. The reader checks them against the match settings and accepts the historical representation.
4. A new revision that changes simulation, adds synchronized mutable state, or introduces a wire command must acquire its own negotiated match, save and replay representation before it can ship. API 1 supports command compilation into the existing training operation. Maps and downloaded room metadata cannot register native code.
5. Exercise the ordinary command card, disputed admission, lockstep, checkpoint restore and replay before release. Run `tests/run_rule_hooks204.py --core CORE --map BOTTLENECK_SCM --jdk JDK17`. Adding `--previous PREPARED_1_9_22_SOURCE` also compares the final simulation hash and replay bytes between releases.

The physical engine hook sites are maintained in `patches/native-rule-hooks204.patch`. `scripts/prepare_native.py` installs the registry and implementations when preparing a fresh native engine.
