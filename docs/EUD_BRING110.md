# Pending deaths and Bring in test110

Vulture Control's first chooser kills its Civilian in a Force1 trigger. A later
P7 trigger tests that Civilian with Bring and creates sixty Zealots. The previous
engine filtered the Civilian immediately as soon as its order became Die, so the
chooser changed but the authored enemy wave never appeared.

The shared Bring consumer now counts a pending Die/state0 unit while it remains
in the spatial finder. Remove hides units immediately; killed units leave the
finder when normal simulation death processing runs. The existing owner,
elevation, hallucination, turret, raw-owner, hidden and inverted-location rules
remain. This applies to ordinary UMS and EUD without a map-name check. It changes
no memory address range, native action code, Command census, save field or cache
invalidation schedule.

The caller-owned 1.16.1 executable, SHA256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`,
provides the direct reference. Bring's complete spatial callback at `0x460980`
counts after elevation/hallucination/subunit filtering; it has no order-Die test.
Both Kill and Remove invalidate the shared count cache. Their common handler
only hides the unit first in Remove mode. The executable is inspected as data,
never run or bundled. `tests/inspect_bring_reference110.py` checks ten exact
witnesses, separately from native runtime validation.

The native mechanism test covers both Kill forms, both Remove forms, another
location's fresh count, player separation, next-frame retirement, pending-death
save/restore, hallucinations, hidden units and inverted locations. The original
Vulture acceptance requires the sixty-Zealot first wave, ordinary chooser and
movement controls, saved continuation, and exact every-frame replay in both
timing profiles. Test109's unpatched diagnostic observed zero Zealots; the
isolated correction observed sixty. The final current-build receipts, rather
than that diagnostic comparison, establish delivered behavior.

The current test110 receipts pass all 49 native mechanism checks and ten reference
witnesses. The original-map gate passes both timing profiles for Vulture's
sixty-Zealot wave, with unchanged map inputs, checkpoint continuation and exact
replay.

The same original-map gate extends UnderTower beyond the previous 1,200-frame
window. Its first round begins at frame 2,370 after normal Q/N menu input, and
156 first-round P7 Rhynadons are allocated by frame 3,000. EUD helper allocations
and shop rerolls are excluded from that count. This is expanded verification,
not a newly implemented timer.

Both optional House rows also pass the original wooden-bed text, checkpoint
continuation and exact replay. The Civilian approaches the bed around its south
edge before the original Barracks receives its investigate command. The previous
direct center click was blocked by furniture; no placement relaxation was needed.
Scripted Remove does not increase combat death counters, so that earlier test
assumption is not used as evidence of failed interaction. UnderTower's tower
purchase/queue controls and full map playthroughs remain unverified.
