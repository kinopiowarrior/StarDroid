# Native skirmish transport recovery

An empty Dropship, Shuttle or Overlord now returns to a surviving owned resource
depot after its transport assignment or evasive flight finishes. This applies to
Easy, Normal and Hard native skirmish AI. It includes supply Overlords before
Ventral Sacs and surviving expansions when the main town manager is inactive.

The previous controller released finished airlifts with a Stop order at the
landing site. Native damage evasion also eventually became an idle order, with no
controller responsible for returning the ship. The new owner-wide maintenance
pass runs after town, transport and support assignments, reclaiming only idle,
empty, unreserved ships. An ordinary engine Move carries the return destination;
there are no additional AI timers, phases or serialized fields.

Active evasion, movement, scouting, escorting, loading, unloading, queued commands,
pending passengers, loaded cargo and defense/resource reservations remain owned
by their existing controllers. Campaign, UMS and Original AI behavior is excluded.
The selected depot must be alive, complete, grounded and owned by the computer.
Visible nearby anti-air excludes a destination; this does not introduce strategic
flight-path planning around enemy corridors. No available safe depot means no
invented destination. A home radius prevents repeated idle return orders.

The existing expansion-builder airlift already uses phase 2 while its unloaded
worker reaches the building footprint. Save schema 22 previously allowed only
phases 0 and 1. Its validator now accepts phase 2 only for a builder delivery,
retaining the previous type and passenger bounds and rejecting phase 2 for combat
cargo. The representation and schema are unchanged.

`tests/run_transports117.py` builds the actual native engine and a control with
exactly the transport patch and builder-phase validation fix removed. Its driver
hashes engine sources, build commands, binaries, game inputs and logs. The harness
covers physical return/arrival on all three difficulties and races, real native
evasion completion, actual cargo load/unload, killed final passengers, untracked
cargo, active-order preservation, safe/removed depots, inactive main town,
240-frame synchronized save continuations and the real phase-2 builder wait.

Run with caller-owned game archives:

```sh
python3 tests/run_transports117.py --data /path/to/game-data \
  --compile-lock /path/to/native-compile.lock
```

The controlled scenarios are engine regressions, not a claim of exhaustive map
playthrough or network-session testing. Combined release validation supplies the
separate replay, compatibility and build checks.
