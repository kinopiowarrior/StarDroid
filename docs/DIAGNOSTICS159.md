# Optional diagnostic history

Open Credits and tap **Copy** to copy the current startup, graphics and error
report. Startup timings are recorded automatically. The detailed frame and AI
recorder described below is available to the test harness and stays off during
normal play.

The report contains Java frame work/draw times and native simulation, world,
terrain, sprite, fog and background asset-decode times. Times use the monotonic
wall clock in microseconds. Nested stages overlap; do not add them together.
Graphics measurements describe CPU work/submission, not GPU timer queries or a
phone benchmark. The frame counter and AI/movement ages use simulation frames;
they are not assumed to be seconds. Background decoding has frame `-1` because
it runs outside the simulation thread.

History is deliberately bounded: 64 Java hitch records, 128 native records,
one detailed hitch per stage per wall-clock second, and eight hints of each
kind per wall-clock second. Counts, maxima, overwritten records and rate limits
are disclosed. Native recording and background-worker writes share a mutex;
generation IDs discard late worker scopes from a previous recording. The recorder
uses fixed process-lifetime storage so late workers can safely finish while HD
packs shut down, including with Android's nontrivial mutex destructor. Disabled
scopes only check the flag and do not read the clock or walk game units.

Every 48 advancing simulation frames, at most 256 units per player are examined
and 32 per player sampled, plus at most 128 AI threads. Fixed observation tables
contain 512 unit slots and 256 script slots. Collisions or gaps reset history.
The native recorder and observation tables together use approximately 57 KiB on
the tested host, independent of map size. Java/native copied text is also bounded.

The sampler reports **hints**, not a diagnosis: a distant ordinary Move order
without observed movement for 720 frames; repeated alternating orders without
movement; or a script repeatedly observed at the same short-wait instruction for
3600 frames. Choke points, deliberate commands and legitimate AI loops can cause
these observations. Attack-move units stopping to shoot are excluded from the
stationary-Move hint. Paused/finished games and EUD maps are excluded from these
heuristics; EUD timing still works. Nothing changes orders, pathfinding, AI,
resources, random numbers, saves or network messages.

JSONL record schema `159` uses fixed labels and integer fields. `slow_stage.a` is
duration in microseconds. For `unit_no_progress_hint`, `a` is order, `b` is age,
and `c,d` are position. For `order_switches_hint`, `a,b` are alternating orders,
`c` is observed switch count, and `d` is window age. For `ai_wait_hint`, `a` is
script offset, `b` is opcode, `c` is age, and `d` is town index. Owner and unit
handles are numeric; names, chat, file paths and asset contents are not captured
by this detailed recorder. Existing general/crash diagnostics keep their prior
format. A short newest-history tail may accompany a saved Java failure, after
the exception and stack and within the existing report size limit.

Run `python3 tests/run_diagnostics159.py` for bounded-ring, rate-limit, concurrent
capture, JSONL, Java/crash regression and address/undefined-behavior checks. Add
`--data /path/to/classic-core` to compare live deterministic simulation and full
save bytes with diagnostics enabled versus disabled for 1440 frames each. This
uses caller-owned MPQs without copying them into test artifacts. The JSON report
binds the tested sources by SHA-256 and explicitly records device-test limits.
