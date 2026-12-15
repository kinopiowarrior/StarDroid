# Remaining solo-profile evidence — test107 audit

This is a static inspection of two unchanged original maps and their retained
test105 receipts. It does not relabel those receipts as fresh test107 gameplay
or claim a new compatibility fix.

## Korean Zombie Invasion 2.2

The original file is `63gTbhtT-Korean Zombie Invasion 2.2.scx`, SHA256
`f549de7a48ddcfb36bcca21698aa948d5760268fb4cdbbbf18921f66a068a62e`.

Zero-based TRIG23 at scenario offset `0x40FFD` runs for All Players when Player8
commands at most zero units of type147. Its actions display the authored
“Human Win” text, wait5000ms, then execute Defeat. The original UNIT section has
one type147 placement owned by Player8; the original OWNR marks that slot as
human. No raw Create/Give action for type147 was found.

The retained solo harness closes every human slot except Player1. Its run stops
at frame123, consistent with that missing-Player8 terminal rule and wait. This
is strong evidence for an authored solo outcome, rather than a missing memory
consumer. Exact current-source execution of that trigger has not been added as
a new terminal gate. The existing failed solo profile remains visible.

The retained multiplayer run already checked 443 post-startup enemy creations,
movement, saved continuation and exact replay. Those are historical bounded
results, not a full winning playthrough.

## EUD Sniper Sanctuary II

The original file is `fVTxxdf2-EUD Sniper Sanctuary II.scx`, SHA256
`30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f`.

Zero-based TRIG242 at scenario offset `0x125F42` runs for Force1 when that force
commands exactly zero units of type1. It displays “- Mission fail -” and
executes Defeat. The six playable slots are all Force1 and each starts with one
type1 unit.

Both retained timing profiles issue the ordinary solo movement command at
frame120, from `(952,6051)` toward `(888,6051)`, and end in Defeat at frame174.
They verify the movement and replay but terminate before the save-continuation
gate. Static source identifies the terminal rule, but does not establish why
the remaining solo unit disappeared. That causal step needs an original-map
trace before any engine correction is justified.

No unsupported-memory failure appears in either of these solo receipts. The
next useful work is focused terminal/control tracing, not speculative changes
to shared memory or movement rules. Original maps and trigger records remain
unchanged.
