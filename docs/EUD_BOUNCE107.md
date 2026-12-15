# Bounce Ball: deferred placement behavior

The unchanged `EUD Bounce Ball II 0.8` remains unsupported. Test107 does not
silently repair the map's unit data or substitute a different collision rule.
The current evidence does not justify a reusable gameplay fix.

## Verified boundary

The original map shrinks a preplaced Scourge's units.dat dimensions at frame2
from `(12,12)..(11,11)` to `(1,1)..(0,0)`. The stationary unit stays at
`(752,6928)`, with its original cached search rectangle
`(740,6916)..(763,6939)`.

At frame10 a placement query reaches `(760,6920)..(791,6951)`. The cached
rectangle admits that blocker, but the placement skip uses the current DAT
right edge. The unaligned rightward increment is `752 + 0 + 1 - 760 = -7`;
eight-pixel alignment produces zero. Test105's explicit nonprogress error
prevents an endless search. Test107 observes this same rejection without
altering the candidate, unit data, search result or trigger.

The supplied classic executable's pinned rectangle query at `0x4308A0` admits
the same witness through its cached x/y edge lists and expanded-query live
left/top filters. Its perimeter search at `0x49CDC0` uses the same live-DAT
skip arithmetic. Seven instruction spans remain checked by
`inspect_eud_placement105.py`. This is static instruction/arithmetic evidence,
not execution of the original client.

The earlier [first-hand EUDUnitSize reproduction](https://staredit.net/sc1db/file/4041/)
describes original-game freezes after changing preplaced dimensions. It supports
this failure class, but does not prove that this exact Bounce archive freezes
in every original client. Neither a successful run of this exact archive nor
its intended client/version has been established. A newer or alternate client
requirement remains unproven.

## Current diagnostic

`tests/run_bounce107.py` builds observation hooks only in a private prepared
snapshot. `native-engine/bwgame.h` in production is not modified. The report
binds original map/assets, production sources, instrumented sources and the
native binary by SHA-256.

The six cases are Classic/Modern timing with occupied multiplayer,
ordinary solo and one-human LAN. They verify the original startup shrink,
unchanged cached bounds, exact rejected query, repeatable save continuation to
the boundary and eight frames of exact startup replay. The report explicitly
sets `diagnosticOnly=true`, `mapCompatibilityPassed=false` and
`productionModified=false`. All six diagnostic cases pass: 240 explicit probe
checks, 48 startup replay frames and six restored continuations reaching the
same rejection. These counts cover only the short startup prefix.

These checks are not ball-control acceptance or a winning playthrough. The map
also has an authored solo rejection later in its program; this investigation
does not remove it. There is no physical Android or radio-network result.

## Acceptance requirements for later implementation

1. Establish a successful original-client run of this exact archive, with the
   client version, player roster and initial settings recorded. If it also
   fails there, record the map limitation instead of promising compatibility.
2. Capture the first relevant difference before the placement stall: DAT write
   timing, spatial-index insertion/update, cached edges, query results and
   CreateUnit candidate sequence. Determine whether the cause is a shared
   engine difference, a supported client feature or an external dependency.
3. Implement only the proven shared behavior. Automatic reindexing after every
   DAT edit, discarding a cached blocker, forcing a positive step and skipping
   a failed CreateUnit are not interchangeable fixes and currently lack proof.
4. Check stationary and moving units, dimension growth/shrink, packed/masked
   writes, preplaced and newly created units, ordinary placement and map edges.
   Preserve deterministic saves, replay and multiplayer viewpoints.
5. Run the original map through normal start and its authored D/A/W ball
   controls, with omitted-input counterfactuals. Keep an initial startup pass
   separate from sustained gameplay and full-win validation.

Revisit this boundary when those reference inputs are available. It does not
justify implementing an entire alternate client layout now.
