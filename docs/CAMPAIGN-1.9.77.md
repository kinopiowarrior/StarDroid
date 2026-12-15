# StarDroid 1.9.77 · Normal campaign AI

The pre-release simulation tests for build 258 ran on a Linux host. The comparison target is PC 1.16.1 with Hard campaign AI off. The source package contains no new APK or native libraries.

## Changes

- A trainer may take a second paid AI order while a guard is in production. Each commitment tracks its slot. A town visit removes eligible waiting orders in increasing slot order, refunds them and updates the surviving slot references. The active unit stays in production.
- Bunker staffing now considers how much ground and air defense a region would retain. A town visit counts a soldier once, deducts it after reassignment and gives preference to spare military units. The fallback can draw from less urgent posts. Marines already entering a transport and Firebats have different eligibility rules. A soldier inside a bunker must unload successfully before transferring.
- At the opening defense pass, the controller can repeat the mission's list of defenders until the requested strength is met or the list makes no progress. It budgets air and ground separately. The port derives priorities from its own saved territory and town records. This remains an approximation of the PC region manager.
- The Normal AI recovers an idle computer patrol lost during map setup. Scouts use a 15-tick timer and select up to 16 candidate areas in each preference group. They consume a random choice when a group is available and mark the destination visited. Their target still depends on StarDroid's territory classification.

These changes are gated to Normal campaigns with the new simulation rules. Hard and skirmish settings keep their existing behavior. Replays explicitly marked with an older engine use the prior rules. Save schema 67 is unchanged. Application, simulation, Nearby and room protocol builds move together to 258. No seed, recorded choice, mission ID or timing override was added to game logic.

## Measured changes

The sample covers 24,441 paired observations in 17 recordings from nine entries. Each run starts with the recorded initial seed and advances naturally. The 45 nonrandom columns include time, player totals, composition hashes, resources, staging and a script sample. Strict scoring adds every available random-state column. Neither score examines the complete world.

| Matching samples | 1.9.76 | 1.9.77 | Change |
| --- | ---: | ---: | ---: |
| All 45 nonrandom fields | 5,837 | 6,406 | +569 |
| All stored fields | 3,701 | 3,704 | +3 |
| Unit composition hashes | 6,887 | 9,958 | +3,071 |
| Unit counts | 9,011 | 10,763 | +1,752 |
| Minerals and gas | 6,073 | 6,945 | +872 |
| Sampled script | 23,555 | 23,617 | +62 |
| All players' staging regions | 21,189 | 21,189 | 0 |

The 569 added matches consist of 317 from The Trump Card, 215 from First Strike, 28 from Omega and nine from Return to Char. All 5,837 previous full matches on the 45 fields survived. The Reckoning gained three strict matches at frames 19–21. The next scout choice count still differs at frame 22. Of the 24,441 observations, 18,035 still have at least one nonrandom mismatch and 2,702 differ only on recorded random fields.

In First Strike the computer now pays for the second Firebat at frame 203 and matches the PC resource changes through the two early sets of queued orders. The refund at frame 307 is 400 minerals and 125 gas. At 371 it is 100 minerals. The attack staging flag clears at 3252. PC cleared it at 3190 and the previous build at 3128. The error is now 62 frames late, previously 62 frames early.

A separate set of 10,505 position and order observations in First Strike and The Trump Card improved from 10,176 to 10,210. All 204 Dropship observations still agree.

## Differences and limits

Individual fields can regress on a frame that already differed elsewhere. In the long Omega recording, slot 6 previously matched the staging code in all 4,998 observations. Now it matches 1,870. Slot 1 gains 31. The total requiring all eight staging codes to agree is unchanged. Two recordings of The Trump Card have fewer matching unit counts. The separate test package lists every recording and its first newly mismatched field.

Substituting the recorded PC random state at eligible frame boundaries brought staging to 24,379 matches. On the 45-field score it gained 32 observations and lost 49, giving 6,389. In Omega, four of six local route inputs were sufficient for all 4,998 staging samples to match. Only 133 samples matched all 45 fields both before and after this experiment. Resetting random state is confined to the observer. It hides some earlier causes of divergence and cannot substitute for reproducing random call order.

The host executed 272 scenarios on 64 entries for 7,051,874 frames, including 16 extended scenarios. The isolated PC route selector agreed on staging region, destination and outgoing random state for 1,219 decisions across 43 entries. The inputs are host world states. They do not show that an independent PC playthrough reaches those states. There were 0 tracked waits longer than 3,000 ticks. The longest monitored wait was 2,666. Movement to a gathering point took up to 2,938 ticks. A run can end before the planned attack.

| Mission | Departures in the idle run | Departures in extended survival |
| --- | ---: | ---: |
| Omega | 6 | 39 |
| The Trial of Tassadar | 8 | 24 |
| Return to Char | 8 | 31 |
| The Reckoning | 3 | 3 |

Separately, all 77 reload checks matched over 55,440 continuation frames. A second host reproduced all 24,441 legacy frame rows through the seed and standard gameplay columns. Seven mode controls passed. No duplicate slot or type mismatch appeared in 5,528 building frames with multiple AI reservations. The isolated production functions passed 120 patrol decisions, 2,160 surplus checks and 240 queue transitions using PC outputs. These are controlled tests. Movement, pathfinding and the strength of a live region still affect actual decisions.

### Mission timing risk

Four missions ended sooner in the first hands-off comparison. A follow-up used eight common seeds per mission. The table shows the median of the observed stop frames. Ongoing games count at the 18,000-frame cap. Earlier defeat under these conditions can indicate a difficulty change. PC outcome timings are unavailable for these cases.

| Mission | 1.9.76 | 1.9.77 | Earlier on |
| --- | ---: | ---: | ---: |
| The New Dominion | 12,870.5 | 12,157.5 | 4 of 8 |
| Eye for an Eye | 9,083 | 9,079 | 6 of 8 |
| Homeland | 11,751 | 7,023.5 | 4 of 8 |
| Emperor's Fall (Birds of War) | 5,863.5 | 5,460.5 | 7 of 8 |

With the first seed, both builds staged an attack in The New Dominion at tick 1508. The destination differed. The protected objective disappeared on frame 4299 in build 258 and 11957 in build 257. In Eye for an Eye two of eight new runs ended on frame 2460. The nearly unchanged median hides those early losses. No mission-specific timing was forced to match an older build.

Among 480 player slots still observable in both builds at frames 1800 and 7200, the same 87 slots collected minerals and the same 86 collected gas. This checks for stopped collection only. It does not verify identical collection rates.
