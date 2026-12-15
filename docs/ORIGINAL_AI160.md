# Original AI resource depletion (build 160)

This change applies only to non-UMS skirmishes using the Original AI setting
(`melee_ai && melee_ai_level == 3`). The stock AI bytecode, attack compositions,
wait instructions and resource costs are unchanged. Campaign, UMS and the
other skirmish AI settings retain their existing policies. No saved field or
save schema is added by this patch.

## Defects and behavior

Original workers retain a logical producing town. The old mining manager only
searched that town's nearby mineral fields. Native worker orders also search
only a short distance after a field disappears, so neither could find a remote
completed expansion. Workers consequently stood idle beside an exhausted home
base while the expansion still had minerals.

When a town has no positive local mineral fields, eligible idle workers now
receive ordinary gather orders to reachable fields beside a completed owned
depot. If those lines are all spent, unclaimed reachable fields are a second
choice. Fields beside another occupied base are excluded; this does not promise
that every travel route avoids enemy territory. Cargo returns before reassignment.
Construction, repairs, scouts and transport reservations are preserved.

Logical town ownership remains unchanged. A borrowed miner or queued replacement
credits one reachable destination town, with deterministic nearest-depot ties,
so two towns do not each recruit a replacement for the same worker. A spent
town with another completed base normally stops reserving money for a vanished mineral
line while any live or queued worker remains. With no workers anywhere, one
ordinary paid recovery worker can be produced. Stock `get_oldpeons` can also
transfer the final local builder. If a spent town has an unmet, allowed
worker-built construction goal and no local live or queued worker, one of its
already-authored paid worker requests may proceed. Native prerequisites and
type limits still apply; queuing that worker closes the exception immediately.
This does not refill the former mineral quota or move another town's worker IDs.
Actual script counts and waits are never forged to skip a stock requirement.

Logical town transfers could also leave a still-productive home refinery with
no local workers. After an established mineral line is spent, existing fresh
owned refineries can be staffed across town boundaries with ordinary gas orders.
After an owned refinery is exhausted and no fresh refinery is usable, a positive neutral
geyser beside a completed owned depot can receive one paid refinery order,
subject to normal availability, limits, resources, placement and reachability.
A usable fresh refinery or pending refinery order prevents duplicate construction. Busy workers
and carried cargo retain their orders.

A separate natural-run stall left a Probe about 74 pixels from an invalid
Archives placement, outside the native 70-pixel build check. Its unpaid queued
reservation then blocked all later prerequisite progress. After mineral
depletion, a nearby invalid unstarted Probe placement is released so the same
stock construction request can retry. Valid sites, journeys beyond 128 pixels,
and started warp-ins retain their orders; cancelling the unpaid reservation
does not refund or mint resources.

The external behavioral evidence is AISE's default implicit gas management:
[ai_spending.rs](https://github.com/neivv/aise/blob/master/src/ai_spending.rs)
lines 298–338 and
[aiscript.rs](https://github.com/neivv/aise/blob/master/src/aiscript.rs)
lines 862–920. The fetched file blob hashes were
`334a83e9f0187bc0d92cda94d1920eb0989c3bc4` and
`f8777712842ee5bfea0dda697e338dd7cb3411d8`, respectively; these are file blob
identifiers, not repository commit identifiers. They show that restricting gas
construction to explicit script counts is optional and disabled by default.
StarDroid's post-depletion timing and two-worker staffing are conservative local
policies, not a claim of exact retail implementation.

## Reproduction and validation

`tests/run_ai_depletion160.py` rebuilds the genuine delivered 1.8.17 source ZIP
and the candidate, using identical tests and caller-supplied original core
MPQs. The generated connected map has ordinary 1500-mineral fields and
5000-gas geysers. Both SC and Brood War stock scripts are exercised for each
race. The human target is invulnerable so observation can continue.

Natural profiles do not remove armies. Separate attrition profiles destroy only
outgoing combat units after they leave the home area, creating repeated paid
replacement demand. They neither raid the home economy nor grant resources.
Worker identity reuse and actual mineral deliveries establish economy recovery;
physical departure of newly produced combat units and later stock attack
launches establish recovery under the separate loss stress.

Focused cases exercise cargo, busy workers, town quotas, queued production,
fresh-gas staffing, real paid refinery construction, rejection conditions and
deterministic saved continuations. Some boundary cases deliberately construct
unit/order states and a disconnected path-group condition. These are isolated
policy tests, not natural-play evidence.

The authoritative final result is `validation/ai-depletion160.json`, including
source, compiler dependency, executable, fixture and input hashes. Do not treat
development logs as a release pass. Retained save/campaign/observer coverage is
reported separately by the retained160 runner. No physical Android performance
measurement or parity with the closed-source retail executable is claimed.

## Final result

All 12 candidate profiles passed 120,000 frames each. Every original home-worker
cohort resumed mining at completed expansions, including all six natural runs.
All 12 genuine 1.8.17 controls reproduced the recovery defect. The 12 paired
frame 8000 synchronization hashes matched exactly before depletion. Each
candidate profile also passed a 720-frame saved continuation, comparing every
frame after restore. The focused suite passed 9,578 checks.

The separate outgoing-loss stress produced these post-depletion results:

| Stock script | Original miners reused | Actual mineral returns | Later attack launches | New combat units leaving home |
|---|---:|---:|---:|---:|
| SC Zerg |14/14|1,490|8|225|
| BW Zerg |24/24|1,590|14|1,352|
| SC Terran |16/16|1,847|4|87|
| BW Terran |22/22|3,214|5|518|
| SC Protoss |14/14|1,629|2|17|
| BW Protoss |23/23|1,929|4|43|

The SC Protoss natural and outgoing-loss runs both completed Archives and
Tribunal after the construction fixes. No stock training or attack wait was
bypassed to obtain these results.

The retained suite passed 9,761 checks against the same final candidate. It
loaded eight genuine build 159/schema 24 saves, matched 1,920 old continuation
frames, and checked 3,750 observer playback frames plus save/seek after natural
mineral depletion. See `validation/native-retained160.json` for its scope.

The final run reused the already-compiled genuine 159 control after verifying
its original archive, identical shared harness, compiler version/flags, all
compiler dependencies, preprocessed translation units, executable and generated
fixture provenance. The candidate was rebuilt and all 24 long simulations ran
again. Historical baseline receipt metadata remains unchanged; current candidate
source hashes are recorded separately.
