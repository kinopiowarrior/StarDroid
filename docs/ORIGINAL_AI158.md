# Original skirmish AI repair

The failures were in the native AI manager and interpreter, not the difficulty selector. The Original option still selects the player's imported `TMCu`/`PMCu`/`ZMCu` or `TMCx`/`PMCx`/`ZMCx` scripts. This patch does not replace those scripts with the Easy/Normal/Hard manager, add resources, ignore prerequisites, or substitute a different army composition.

## Reproduced causes

- `wait_force` was a passive completed-unit wait. It must also request training. The supplied stock Classic Terran script trains six Firebats then waits for eight; Classic Protoss trains ten Zealots then waits for twelve. The fixed instruction reuses the existing paid wanted-unit queue and completed counters. `wait_train` remains passive. This proven interpreter correction also applies to campaign/UMS scripts.
- Original skirmish `attack_prepare` blocked the script waiting for a complete army instead of starting asynchronous preparation. An empty `attack_do` also waited forever. Stock Brood War Protoss executes that empty flush before adding its first wave. Preparation now runs alongside economic instructions, takes later completed recruits, and has the original 120 in-game second limit (1,800 simulation frames). `attack_do` waits for launch; no-unit timeouts remain visible long enough for the 30-frame script retry to observe the 24-frame manager's result.
- Finishing a preparation and clearing its composition must not abandon the army already attacking. Launched groups retain their unit IDs and target separately from the next preparation. Tanks and Lurkers can unsiege/unburrow, resume movement, and retarget; local defense and bunker assignments take priority. Groups discard dead or transferred units and release remaining units when their objective is gone or progress expires.
- The native 32-pixel building-spacing preference could reject every legally powered second-Gateway position. The before-state census found 13 valid powered sites, all rejected by spacing/perimeter rules; eight remained valid with compact placement and the existing add-on, queued-building, resource-route and authoritative placement checks. Original skirmish now retries compact placement after its preferred spaced search fails. Other AI policies keep their previous placement behavior.
- Worker build/wait goals were local to each town but the worker cap was global. Brood War Zerg waited for 30 main-base Drones while its global cap of 30 was split into 27 main-base and three expansion workers. Original skirmish now applies worker caps locally, including queued workers. Existing saved worker lists keep a worker attached to its producing town when a gathering route crosses another town; otherwise expansions repeatedly replaced workers that had merely walked away.
- `transports_off` wrongly rejected an explicit scripted transport request. Both supplied Protoss scripts request a Shuttle before enabling automatic transport management. Original skirmish explicit wanted-unit requests can now train that paid unit; automatic transport requests still obey the flag. Campaign/UMS and other difficulty policies retain their previous transport-manager behavior.

## State and compatibility

Gameplay/replay and network engine version is 158. Save schema 23 stores launched assault groups; schema 22 and earlier remain readable and initialize those new groups empty. Existing blocked `wait_force` threads resume from their saved instruction and wake time. No script rewrite or new-match requirement is needed for that wait. The repair cannot reconstruct assault membership that older versions already discarded before the save was made.

Groups are bounded by the native 1,700-unit capacity. Validation rejects duplicate retired membership, overlap with a live preparation, invalid targets/times, empty groups and oversized collections. Serialization, restore commit and deterministic network hashes include the new state. Checks are scoped to the new collections, without imposing new uniqueness requirements on older campaign live-attack arrays.

## References and test limits

Primary reverse-engineering notes by Neiv document the distinction between `train`, `wait_force`, `wait_train`, asynchronous `attack_prepare`, blocking `attack_do`, and the 15-frame in-game second:

- https://staredit.net/topic/17370/
- https://staredit.net/topic/17370/1/

The script-author command reference describes automatic transport suppression versus explicit training:

- https://pr0nogo.wikidot.com/rs-ai

The user's imported archives supply the actual stock script bytes, unit data, map terrain, costs, prerequisites and native production behavior used for validation. Private archive data and disassemblies are excluded from the source package. `validation/ai158.json` records the exact runtime results and limits. These are host-native tests, not a physical Android playthrough or a claim of frame-perfect equivalence with Blizzard's closed-source AI manager.


The sustained-match fixture is a generated 128×128 connected map with 20,000-resource nodes and several legal expansion sites. It runs the imported stock scripts without changing AI starting resources, unit statistics, prices or prerequisites. The fixture removes outbound armed units periodically and, after the first launch, removes up to three armed units near the main base every 2,400 frames. Those are controlled native unit deaths, not attacks simulated by an opposing army. A real production building is destroyed at frame 30,000; success requires a subsequently completed replacement, at least two launched attacks and an expansion depot.

Earlier runs on the existing Weave map and runs without losses near the main base remain diagnostic limits. In the latter, Brood War Zerg reached the normal 200-supply limit while its stock script requested additional units; its second wave then waited for capacity. The controlled-loss fixture verifies that the script progresses when capacity becomes available. It does not prove that every map layout, army plan or prolonged no-loss situation is free of stalls, nor does it measure AI strength against a human opponent. No blanket resource, supply or prerequisite bypass was added to make those cases pass.
