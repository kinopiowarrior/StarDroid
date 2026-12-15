# Native team AI endurance validation (test115)

The final test115 source passed four native team skirmishes using the original game data, normal unit statistics, AI scripts, resource gathering, construction, production, and combat. The suite makes no in-match unit, resource, health, or order injections. The passive local player's defeat screen is suppressed so the remaining CPUs continue to simulate.

| Scenario | Frames | Minutes at 24 fps | Waves after minute 20 | Combat deaths | Longest eligible BC idle | Longest spare-army idle |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Normal 2v2 | 43,200 | 30 | 0; combat ended earlier | 243 | 80 seconds | 60 seconds |
| Normal 3v3 | 43,200 | 30 | 30 | 489 | 80 seconds | 60 seconds |
| Easy 2v2 | 28,800 | 20 | Not sampled | 183 | 90 seconds | 10 seconds |
| Hard 3v3 | 28,800 | 20 | Not sampled | 352 | 60 seconds | 60 seconds |

No scenario accumulated a sampled interval with an entirely idle offensive reserve of at least four units. Defensive, bunker, and transport reservations are excluded from spare-army checks. Offensive ownership includes both the main town and expansion towns. Idle intervals without a living enemy are excluded. In the Normal 2v2 run, the winning CPUs last had enemies at sampled frame 28,560 (19 minutes 50 seconds); the remaining time is simulation endurance, not late 2v2 combat coverage. The Normal 3v3 run retained living enemies throughout all 43,200 frames.

Each scenario also passed an exact late-match save restore, a further 240-frame continuation comparison, and 2,400 frames of same-build replay parity. These are not independent replay-seek or separate-peer tests.

`validation/ai-teams115.json` contains the final report, source and game-data hashes, compiler commands, executable hash, and individual log hashes. All recorded sources and caller inputs remained unchanged during this run. The final `campaign_ai.h` SHA-256 is `3718842105b009faaf00455e055e3bb819adc67f7cb8f4f9152eb40ca6886f86`.

## Negative control

The same Normal 2v2 scenario was also built against the unchanged test114 engine headers with the current test115 wrapper and test harness. This is a diagnostic comparison of the older AI, not a claim to have run the delivered test114 application. It reproduced the report from an ordinary starting economy: at frame 43,200 the three CPUs had 17, 18, and 15 combat units, each with an idle Battlecruiser, despite living opponents. The first CPU's eligible Battlecruiser remained idle for 21,840 sampled frames (15 minutes 10 seconds), and its eligible spare army remained idle for 5,760 frames (4 minutes). The new 150-second dispatch contract failed as intended.

The negative-control report is retained in the working validation evidence as `private/ai-teams115-before-contract.json`. Its report correctly records a source mismatch because the Python runner's compilation-staleness guard was strengthened during that run. All compiled C/C++ sources, engine headers, native test source, fixtures, and game data were unchanged; the runner alone changed. This diagnostic is not a passing release gate. The final test115 run used the strengthened runner without source changes.

## Reproduction and limits

Run `python3 tests/run_ai_teams115.py --data PATH_TO_GAME_DATA`. The runner creates two original CC0 regression maps from `tests/create_ai_teams115.py`, builds the native executable under the shared compilation lock, and records four scenarios. The maps use connected stock desert terrain, four or six starting locations, and high-resource mineral and gas fields to support prolonged ordinary economies. They contain no triggers or modified unit statistics and are testing fixtures, not playable-map deliverables.

This coverage is limited to these connected-terrain scenarios. It is not an Android device run, a replay of the reporter's exact matches, or a complete playthrough of every map. Focused stale-target, survivor, inaccessible-terrain, transport, and order-preservation cases are covered separately by the AI regression suite.
