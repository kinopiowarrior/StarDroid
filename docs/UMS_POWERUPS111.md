# Common powerups and CTF corrections — test111

This pass corrects shared ordinary UMS behavior. It does not add a separate
Capture the Flag lobby mode or change community maps.

## Capture the Flag

The flag lifecycle already existed in test105: placement, real flag creation,
pickup, carrying, death/drop, timed return and capture. The audit found an actual
timing error in that implementation. Retail address `0x58D6F8` stores elapsed
**game seconds**, not simulation frames. The beacon placement period and initial
flag creation therefore use 600 active game seconds (10 game minutes), normally
9600 simulation frames. Paused time does not consume this period.

Test111 fixes the native placement validator, beacon orders and placement button
using the same scenario clock as the Elapsed Time trigger condition. Existing
captured/placed flag progress is retained when loading saves; the engine does
not remove already-created flags to rewrite an old match's history. Start a
fresh CTF match to observe the corrected initial deadline.

Pickup eligibility, the 337-order-tick dropped-flag return, original flag owner,
carrier reveal, one-shot placement and capture consumption remain. In UMS,
scoring and victory are authored by the map; no automatic point award or
respawn rule is invented.

## Other carryable map objects

All eight mineral/gas pickup objects (unit IDs 220–227) now use the common
worker-cargo lifecycle, alongside the six existing campaign objects. They are
map cargo, not a new automatic mineral/gas reward.

The common pickup search now follows the verified retail filter: first eligible
worker in a rectangle extending 24 pixels from the object, completed, not
burrowed or hallucinated, and not already carrying another powerup. An ordinary
mineral/gas load is replaced. Disability and nonplayable ownership alone do not
exclude the worker. Only Flag rejects its own owner's worker.

Pickup now uses ordinary order cadence without an additional drop cooldown.
Invalid-terrain drops return to the object's recorded origin before placement.
The existing nonflag saved carrier representation is retained; no new fields or
save schema are introduced.

## Evidence and limits

`tests/inspect_powerups111.py` checks 44 pinned retail instruction witnesses,
including the 16-frame seconds divider. It explicitly corrects the old test105
interpretation without rewriting historical reports. The external primary
reference is GPTP's [powerup orders](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/orders/powerup.cpp)
and [build command receiver](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/recv_commands/CMDRECV_Build.cpp).

`tests/run_powerups111.py` exercises original CC0 fixtures with ordinary movement,
all fourteen nonflag object types, carrier death/drop, eligibility, resource
replacement, invalid-terrain return, saves, replays and both timing profiles.
It also reruns the CTF lifecycle with the corrected deadline and verifies
Pause Game/unpause/save behavior. Test fixtures remain outside the requested
community-only map collection. Static witnesses and native tests do not imply
physical Android testing or complete UMS parity.
