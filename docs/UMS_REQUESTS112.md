# UMS AI requests and Original CPU policy — test112

This cycle replaces several superficially supported AI commands with their distinct original behavior. Ordinary UMS scripts use this policy regardless of the selected skirmish difficulty. Original is CPU difficulty 3; Easy, Normal and Hard retain their existing economy, roster and technology supplements.

| Command / manager | Implemented behavior |
|---|---|
| `build` | Persistent town request with its authored priority. Original quantity range 1–30 and 100 town request slots are enforced for newly issued unit requests. A zero quantity is an empty request, not cancellation. |
| `player_need` | Separate persistent player-wide owned-unit goal at priority 80. Queued production reserves the remaining deficit instead of repeatedly scheduling duplicates. |
| `train` | Tests the actual unit counter, writes one player-wide wanted unit when short, and retries after 30 frames. It stops requesting replacements once its threshold is met. It does not become a permanent build goal. |
| `do_morph` | Tests the completed-unit counter, writes the same one-shot wanted slot, then continues immediately. A later write replaces the earlier wanted type. |
| `defaultbuild_off` / `default_build` | Disable and enable actual fallback production. The fallback requires at least 600 minerals and 300 gas. It uses the original producer preference table, existing technology and real paid train/morph actions. It does not invent additional technology buildings. |
| `define_max` | Player-wide production limits; zero means unlimited and 255 prohibits that type. |
| `farms_timing` / `farms_notiming` | Restore or suppress advance supply construction. Timing uses the original threshold of fewer than 13 half-supply units remaining; no-timing still responds to an actual supply block. Existing pending supply production reserves the request. |
| `build_bunkers` / `wait_bunkers` | Mark at most three eligible owned regions, request actual SCV construction in those regions, and retry the wait after 30 frames while region work remains. |
| `build_turrets` / `wait_turrets` | Corresponding six-region turret requests and 30-frame wait. Bunker and turret flags are independent. |
| `fatal_error` | Stops the offending script with its explicit diagnostic. The original executable's process-terminating error routine is intentionally replaced by the existing controlled native AI error path. |

Spending now compares unit, upgrade, technology, wanted-unit and static-defense work in one player-wide priority order across towns. A feasible high-priority campaign request reserves resources while it waits, including after the interpreter's wanted slot has been consumed. Invalid, prohibited, already-satisfied and unavailable-prerequisite goals do not occupy the active queue or block lower work. Valid occupied producers retain a budget reservation. Higher-priority unit deficits fill available producers before lower-priority work is admitted. This fixes research starvation and one-shot campaign requests disappearing during a temporary resource shortage. The original campaign-policy distinction is retained: noncampaign unaffordable one-shot work is dropped rather than kept indefinitely.

The original fallback table is: Larva → Hydralisk / Mutalisk; Barracks → Marine / Ghost; Factory → Goliath / Tank; Starport → Wraith / Battlecruiser; Robotics Facility → Reaver; Gateway → Dragoon / Zealot; Stargate → Scout / Carrier. Secondary choices obey the original first-choice limit or availability condition, rather than rotating arbitrarily. Normal action checks still own map restrictions, technology, costs, supply, morph rules and build time.

Original uses local town membership, local refinery selection and scripted worker goals. Gas staffing counts only the current town's workers, so an established gas line cannot prevent another town's refinery from receiving workers. Original scripts also retain their authored wide-placement policy. UMS and Original both support actual Archon and Dark Archon merges from eligible local Templar pairs. The custom skirmish supplements for extra workers, automatic expansion, extra units, automatic technology and hero budgets are gated to Easy / Normal / Hard. Shared placement validation, real production, ordinary unit spell behavior and native game-mode victory handling remain shared.

Schema 21 stores the new per-player wanted slot, default-production and farm-timing controls, each town's player-wide requests, and up to 63 pending one-shot spending records per player. Permanent goals already persist in their towns and reconstruct their priority work each management pass. Region construction flags live in the region state from this cycle. Multiplayer hashes include this state. Older saves initialize the new controls to enabled default production and timing, with no pending wanted unit, spending record or player-wide request; older build goals above 30 remain loadable.

## Evidence and reproducibility

Primary reference: the caller's StarCraft 1.16.1 executable, SHA-256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`, inspected statically and never executed or redistributed. Relevant functions include request insertion `00431F90` / `004323D0`, player request processing `00436320`, train/do_morph dispatch `0045B96C`, wanted/default production `00433890`, default limit testing `00447830`, supply requests `00433730`, region flags `00438870` / `004387E0`, and waits `00436BD0` / `00436B90`. `tests/inspect_ums_requests112.py` pins small instruction witnesses and the reference hash.

The open-source reference [teippi AI structures](https://github.com/neivv/teippi/blob/master/src/ai.h), blob `2fbab01c4e189ce4e40bd0ba7d2b3957112e8fd1`, confirms the player wanted-unit field, per-player build limits, town request array and region flags. The implementation here is new native code, not copied executable code.

Run the original request fixture with:

```sh
python tests/run_ums_requests112.py --data /path/to/caller-mpqs --compile-lock /path/to/native-compile.lock
python tests/inspect_ums_requests112.py --exe /path/to/StarCraft.exe --output validation/original-requests112.json
```

`patches/native-ums-requests112.patch` reproduces the prepared engine changes. The fixture checks paid queues and building placement, object versus queued counts, request lifetime, original thresholds, actual Archon merges, player-wide priority and starvation cases, saved resource-wait continuation, multiplayer hashes and direct Easy/Normal/Hard versus Original/UMS economy controls. It also verifies that 105 already-completed high-priority research goals cannot starve an unfinished lower goal at the 63-entry admission boundary. Existing historical reports are preserved.

## Native adaptation boundary

These changes provide original script decisions and observable request behavior on OpenBW's simulation. Native town membership, pathfinding regions, placement search, and the existing 24-frame management cadence are used. The native spending scheduler admits up to 63 eligible goal groups per pass and preserves the one-shot requests that lack a persistent script goal. The original heap stores individual missing copies instead of grouped goals, so exact ordering when many producers or more than 63 simultaneous missing copies compete can differ. Equal-priority work follows deterministic native insertion order rather than the original heap's internal swap order. These are precise scheduling differences; resource priority, campaign waits, request lifetime and successful paid production are implemented. Static-defense waits clear once actual construction exists in the requested region, with observation at the native management cadence. Full playthrough parity across all ordinary UMS maps remains a separate validation task.
