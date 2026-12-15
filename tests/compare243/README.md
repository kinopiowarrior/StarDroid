# StarDroid 243 comparison guide

Run the commands in [BUILD-1.9.62.txt](../../docs/archive/BUILD-1.9.62.txt) with the prepared 1.9.61 source and the supported PC executable for the strongest check. The desktop probe compiles the shipping engine. The PC tests use isolated 1.16.1 routines under Unicorn. The supplied archives and executable stay outside the source package.

## Reproduction

Run from the project root after preparing both versions.

~~~sh
python3 tests/run_retail243.py --only retail243 --only stats243 \
  --core /external/data --work /external/test \
  --pc-exe /external/StarCraft.exe --previous /external/StarDroid-1.9.61 \
  --java-home /external/jdk --json-jar /external/json.jar
~~~

The runner writes a summary to retail243-report.json and the changed rows to retail243-changes.tsv in the work directory. The statistics suite writes normal243-stats.json. No private signing configuration is needed. Omitting the executable selects the recorded PC tables. Omitting the older source skips the independent compilation.

The fixture runs with current rules, the build 242 continuation profile, and both extended-trigger profiles. Each old profile is checked against its stored digest. A separate compilation against build 242 verifies that the earlier results actually came from that engine. When the PC executable is supplied, each recorded answer is also checked against a fresh run of the relevant routine. The scripts use the same ordered inputs as the engine. They calculate expected outputs from PC state, without taking the engine's decisions as the answers. The PC executable digest is pinned by tests/compare236/base.py.

## Reading the rows

Each tag below begins a whitespace-separated row. Input fields come first. The remaining fields are the measured output. Row numbers are one-based within the source table. Players and unit types in the raw inputs use the game's zero-based identifiers. The audit uses P1 through P12. A row with several changes appears once. The formatted audit highlights the main effect and the CSV includes all three full output vectors.

| Tag | Input fields after tag | Measured values |
| --- | --- | --- |
| K | setup, victim type, status flags | Kill and death pairs for the specific type, Any Unit, Men, Buildings and Factories. Then kill points, razing points, kill board, goal board, Kills, Most Kills, Least Kills, specific Deaths, Any Unit Deaths, buildings razed, buildings lost, units killed and units lost. |
| T | setup, owner, selector, condition, category | Counter value or Most/Least truth value. The engine resolves the unsigned count through the condition's comparison threshold. |
| A | setup, owner, selector, action, category, modifier, quantity | Twelve player rows. Resources use minerals, gas, gathered minerals and gathered gas. Scores use produced units, construction, kills, razings and custom. Deaths use a single counter per slot. For Any Unit the PC check confirms the underlying rows were untouched. |
| L | setup, owner, selector, status | Twelve outgoing alliance digits, one per player. Zero means enemy, one means ally and two means allied victory. |
| F | setup, actor, remembered type, flags, default action | Chosen order for ground or fog. A remembered type of 228 is open ground. |
| B | setup, include computers, board action, category, goal | Alternating player and value cells in display order. Blanks are omitted. |
| R | setup, score category, modifier, quantity | Final Units and Structures point fields. The PC Overview columns and their combined total are checked separately. The raw values are unsigned 32-bit patterns before text animation. |
| S | setup, type, owner, count delta, complete, adjust score, flags, queued type | Current then completed counts for specific type, Men, Buildings and Factories. Lifetime production and construction, unit and building score, then used and provided half-supply for each race. |
| D | starting seconds, modifier, amount | New seconds, At Least, At Most and Exactly comparisons against the amount. |
| V | switch index, initial value, operation, seed | New switch, random state, Set and Cleared condition truth values. |

## Limits and controls

- K uses all 228 types and eight setups. In order these are normal, hallucinated, defeated attacker, departed player, defeated computer, same owner, no attacker and neutral victim. To read the numeric leaderboard value for an inactive attacker, the test temporarily makes that row visible. It restores the real status before testing the conditions. B independently checks actual inclusion, sorting and ties.
- T and A use a mixed roster, eight occupied slots, a roster with two defeated slots, zeros, values near the signed limit and a zero first player. The first eight active slots and extra physical death rows have different roles.
- L varies force membership, current player, allied victory, defeated slots and deliberately mixed starting alliances. F varies normal, lifted, hallucinated and burrowed orders. It checks dispatch for the given setup, outside movement simulation.
- B varies roster, amount distribution, ties, high bits and goals. R uses zero or existing points, with and without later earnings. Score comparisons exercise actual component math. They do not measure the graphics or the pace of the result animation.
- S covers live and completed counters, removal with or without a score adjustment, hallucinations, neutral ownership and queued morphs. D tests wrapping, the 99:59:59 cap and high-bit values. V covers all 256 switches, both initial values, Set, Clear, Toggle and Randomize. A set switch can return any nonzero bit mask. The comparison uses the full 32-bit result.
- These fixtures include artificial states and types unavailable in ordinary play. They never advance or save a unit whose type was changed in place. The separate flows use real product objects, damage, transfers, map actions, snapshots and simulation steps.
- Android statistics and backup checks have their own report. They do not contribute to the PC row count.
