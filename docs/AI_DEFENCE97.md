# Scripted defense composition in build 97

Build 96 retained the eight authored defense lists but collapsed them into a
per-type production floor in every town. This made `defenseuse` train units,
trained peaceful towns' complete compositions indefinitely, and dispatched up to
12 arbitrary nearby units without considering the authored composition.

Build 97 treats these lists as reactive defense instructions. Scripted use lists
recruit completed, idle, unreserved military before build lists request any new
units. Duplicate entries preserve the authored proportions and list order.
A request batch survives busy producers and insufficient resources rather than
starting over at its first unit type. Actual native training consumes minerals,
gas and supply, uses the existing technology/map restrictions, and assigns the
resulting unit to the region that requested it. A narrow native production
callback binds that identity at creation, including the second unit from a Zerg
egg, so even one-frame UMS training cannot finish unnoticed between AI ticks.
Nothing grants free units.
Explicit guard/skirmish reservations remain separate permanent town floors.
UMS disables optional nearby-defense assistance at setup; authored defense
commands now bypass that assistance preference instead of being suppressed by it.

## Reference evidence

The caller-owned 1.16.1.1 executable was inspected statically; it is never run,
packaged, or required at runtime. Its SHA-256 is
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
Independent version provenance is recorded in [EUD_RETAIL_PROBES96.md](EUD_RETAIL_PROBES96.md).

| Retail instructions | Verified behavior applied here |
| --- | --- |
| `0x004474F0`, opcode 19–26 handlers | Eight player-global lists, twenty packed unit IDs per list, ordered append; quantities above ten ignored |
| `0x004473B0`–`0x004474EF` | Clear both build and use lists of the selected category |
| `0x0043F145`–`0x0043F1C4` | Select use list using required attack strength and whether either pathing region is unwalkable |
| `0x0043E760`–`0x0043E7C1` | Iterate a complete authored use batch; add successfully recruited units' relevant strength |
| `0x0043F1C9`–`0x0043F24E` | Use successful recruitment before the matching build list |
| `0x0043F270`–`0x0043F30F` | Iterate ordered build entries and credit the ground/air strength table |
| `0x0043FA20`–`0x0043FA6D` | Repeat recruitment/build batches while regional force requirements remain unmet |

The [AI command guide maintained by its original researchers](https://fraudsclub.com/starcraft/scai/)
clarifies that GG/AG target pathable regions and GA/AA target unpathable regions.
The first letter selects ground/air counters. A visible mixed force requires air
counters. This corrects older descriptions based only on the victim's flight
state. [Neiv's original reverse-engineering notes](https://staredit.net/topic/17370/0/)
also establish recruitment-before-production and composition batches.

## Native behavior and persistence

Incidents are keyed by native pathing-region index and kept in stable sorted
order per player. Enemy visibility, live HP-scaled unit strength, current
alliances, terrain reachability, and production availability govern the response.
One unit or producer cannot belong to two responses. Attack waves cannot take a
reserved defender or count it as available when waiting for a new wave; stale units, cancelled training, ownership changes and expired
incidents release their reservations. Clearing a category removes its unsubmitted
batch without cancelling already-paid native training.

Schema 10 saves and lockstep hashes include the exact region, source/victim,
response deadlines, defenders, pending producers/units and ordered unsubmitted
requests. Candidate validation rejects malformed categories, invalid bounds,
duplicate regions and duplicate reservations before committing a save.
For schema 9 and earlier, the old aggregate is validated first, then converted to
explicit guard floors. Nonempty historical lists enable scripted defense; the
old format cannot reveal whether an already-empty list was explicitly cleared.

## Scope limits

This is a native reactive defense implementation, not a port of Blizzard's
complete AI regional state machine. The existing 24/48-frame response cadence,
640-pixel observed threat neighborhood, visibility policy and two-successful-
productions-per-response-tick limit remain native scheduling choices. Threat
strength uses the larger current ground/air strength of each observed hostile;
a mixed threat selects an air-capable composition. Retail's detailed regional
priority, default-minimum-force and max-force management are not newly claimed.
Unscripted maps retain their existing nearby-defense behavior. Original campaign
and skirmish production still runs through its normal manager.

## Verification

`tests/create_ai_defence97.py` generates original CC0 fixtures with authored AI
bytecode. `tests/native_ai_defence97.cpp` tests peaceful use/build behavior,
existing-unit recruitment, forbidden unlisted recruitment, region and producer
reservations, threat category routing, paired clear, ordered production through
resource and busy-producer delays, native completion, atomic saved state and
frame-by-frame replay. Cancellation, producer/defender ownership changes, a
one-frame Marine and a native two-Zergling egg exercise production lifecycles.
The one-frame cases use an explicit test-only unit build-time override.
One unwalkable-region branch test changes only the test's
native region walkability flags; it is explicitly synthetic. The combat fixture reaches its
response through actual unit damage and recorded map triggers.

Measured results and exact source/input/binary receipts are written to
`validation/ai-defence97.json`. An authored fixture alone is not a passing result.

## Ground-map branch instruction

The original `Zerg Special Force Unlimited` map reached unsupported AI opcode 60
at PC 39368 in script `ZMCx` for player 6. Build 97 implements `groundmap_jump`
with its WORD destination and the predicate verified in the same pinned retail
executable. The dispatch entry at `0x0045CAFC` points to `0x0045BAAC`, which reads
a WORD and calls `0x00433110` with the thread owner and location. That predicate
scans active units for any hostile grounded building; owner 11 uses the sprite's
owner. It excludes dying units and does not require completed construction or
player visibility. A clear pathing flag bit 0 qualifies immediately; otherwise
`0x0049CB60` compares the two native path-region group IDs. This is more precise
than the public guide's shorthand about the closest enemy player.

The adapter uses those existing native fields and `is_reachable`, and does not
introduce save state. A malformed operand fails before branching; an invalid
destination fails on the following bounded instruction read. Malformed out-of-map
path lookups stop the thread with an explicit diagnostic; the path-flag shortcut
continues to avoid a path lookup. Focused cases in
`native_ai_groundmap97.h` check both actual bytecode branches, saved waiting-thread
continuation, alliance/neutral owner changes, dying/lifted/hidden units, incomplete
and unseen buildings, multiple enemy buildings, group disconnection and the
path-flag bypass. Region-group and status changes in these isolated predicate
cases are explicit synthetic mutations; actual-map progress is reported separately.

## Further authored AI branches and resource fallback

`race_jump` (57) reads three WORD destinations in Terran/Zerg/Protoss order.
The retail chain `0x0045BBA1` → `0x00432AA0` → `0x004A0F90` finds the nearest
hostile active grounded building to the current town's path-region center, using
native approximate distance and active-list order for ties. Hostility projects
neutral sprite ownership, but the selected race comes from the unit's actual
owner in PlayerArray. No building defaults to Terran; other race values fall
through. Native town placement remains the port's existing town model.
`resources_jump` (84), at `0x0045C3E1`, requires both signed current resource
amounts to meet their unsigned WORD thresholds inclusively before branching.
Focused cases exercise all playable races, neutral/no-enemy fallback, allied and
lifted exclusion, below/equal/above resource thresholds, negative raw amounts and
truncated final operands.

`panic` (68) is a resource-emergency expansion callback. It does not mean combat
panic, nor does it immediately jump. The handler at `0x0045C282` stores a
player-global WORD destination; zero disables it. The deferred retail callback
at `0x0045B590` starts a file-0 expansion script and leaves registration in place.
Build 97 persists and hashes these eight raw destinations, deferring destination
bounds checks until invocation so EUD authors may replace the bytecode after
registration. Older saves default to disabled callbacks.

The native callback checks that each town has a completed resource depot, uses
connected resource patches within the native town area, applies the verified
mineral-capacity formula and gas-opportunity criteria, and suppresses high-stock
non-campaign expansion. It reserves a real worker, uses ordinary transport/site
selection when required, runs the authored callback in the pending town and
pays for actual construction. Sites claimed by allies, enemies or another native
pending town are excluded for this callback. Registration, pending worker/site
state and continuation are covered by focused save/hash checks.

Resource membership uses the port's connected 512-pixel town neighborhoods, not
the absent retail resource-area table. Native management checks one owner every
24 frames (each owner every 192 frames), rather than reproducing the retail
rotating timer. The retail special default-build flag-0x200 expansion heuristic
is not newly implemented. These placement, grouping and cadence differences are
explicit compatibility limits; ordinary nonregistered scripts remain unchanged.

## Resource guards

`guard_resources` (63), through `0x0045C237` and `0x0045B260`, registers requests
at free resource areas and suppresses any site within 288 pixels inclusively of
an existing guard, regardless of the guard type. `0x00462670` records the requested
type and home position with no assigned unit. Build 97 implements persistent
requests using connected native mineral/geyser clusters, excluding all players'
claimed and reserved sites, including allies. Completed eligible units are
recruited; otherwise the ordinary production path spends resources and binds the
actual child when created. A Zerg egg assigns its first child to one request;
the surplus child remains available normally. No unit is granted directly.

Guards return home when idle and are reserved against scripted waves, other
production or defense recruitment, idle garrison maintenance and generic army
transport selection. Explicit map orders still work. Native death, cancellation,
ownership transfer and completed production update the saved reservation. Raw EUD
producer capture releases a still-incomplete old-owner child reservation without
cancelling native production; completed same-owner children still bind normally.
Hallucinations are excluded from recruitment, and assigned hallucinations retire
their guard record as in the retail lifecycle.
The guard manager retains computer-only scheduling, verified at `0x0044893A`.
Campaign guards retire after their third death; retry cadence is expressed in
native simulation ticks. Worker/building/immobile special-unit guard requests
remain explicit unsupported requests because they need other native manager
integration. Existing completed Archons can be recruited, while automatic guard
production does not initiate an untracked two-unit Archon merge. Home return
uses ordinary mobile idle behavior; the existing siege/burrow tactical manager
is not expanded here, so an immobilized guard away from home may remain there.

Schema 10 stores type, home, assigned unit, producer, retry time and death count
for up to 249 resource sites per player. Native site grouping, production retry
cadence and scheduling remain distinct from the original private resource-area
and guard managers. The static inspector checks dispatch, request allocation,
free-site filtering and the inclusive duplicate radius against the pinned file.
