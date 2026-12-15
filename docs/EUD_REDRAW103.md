# Screen redraw memory — test103

The shared EUD dispatcher now exposes the 1,200 bytes at `0x006CEFF8` through
`0x006CF4A7`. Reads preserve all eight bits of every cell. DWORD, masked and byte
writes use the same fixed backing; neighboring fields remain unsupported.
No original map name, hash, or trigger address selects this behavior.

The primary reference is [Teippi `src/draw.cpp` at commit
05c006c2f74ad11285c39d37135aed03d1fb8806](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/draw.cpp).
Its `DrawScreen` checks dirty layer regions, passes `screen_redraw_tiles` to the
Storm redraw operation, copies the game screen to the display buffer, then clears
all dirty bytes. [The matching `src/offsets.h`](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h)
declares the address and 40 × 30 byte dimensions. Reference behavior was inspected;
no Teippi source was copied into this implementation.

The unchanged Bounce Ball startup trigger at `0x109565D0` writes
`0x01010101` to consecutive dirty-grid DWORDs starting at `0x006CEFF8`.
`tests/inspect_eud_redraw103.py` verifies its first 63 writes from the original
map's live trigger dump; `validation/eud-bounce-redraw103.json` records their
exact source/input hashes. These are explicit invalidation requests. The new
bounded original-map run crosses this former boundary and then stops at a new
unsupported write to `0x0058D718`; Bounce Ball is not yet a passing map.
The pinned [eudplib player fields](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/scdata/player.py)
identify that next address as `remainingGamePause`, an eight-byte per-player
pause allowance table. Its pause-permission consumer remains unimplemented.

## Native consumer and timing contract

OpenBW already clears and paints the whole canvas on each displayed frame,
covering every 16 × 16 dirty screen cell. A nonzero map request additionally
invalidates the decoded terrain pixel cache before that full repaint. Requests
are acknowledged only after the full renderer returns successfully. Setting a
byte to zero does not suppress the ordinary renderer or preserve stale pixels.

Canonical bytes clear at the next simulation presentation boundary, immediately
before advancing another simulation frame. This deliberately normalizes the
original client's display-driven clear timing. It prevents a 60 Hz phone, a
120 Hz phone, replay fast-forward, and headless tests from changing subsequent
trigger reads. Values remain byte-exact during an entire trigger pass; repeated
host draws never clear them or change the lockstep hash.

The memory is a single global virtual screen grid, as in the original process;
trigger owners see prior writes in normal trigger order. The native display
request is local presentation state. Switching replay viewers does not write
canonical memory. The mask is serialized in schema16 and participates in the
canonical hash only when nonzero; older saves migrate to an empty mask. Restore
validation rejects dirty memory attached to an uninitialized/non-EUD state.

## Validation

`tests/create_eud_redraw103.py` generates two original CC0 regression maps.
`tests/run_eud_redraw103.py` checks production dispatcher byte/mask/boundary
behavior, actual terrain cache refresh, display-rate/viewpoint isolation,
exact saves, schema15 migration, Classic/Modern timing, and replay continuation.
The machine-readable result is `validation/eud-redraw103.json`; use its
`passed` and `sourcesUnchangedDuringRun` fields when assessing a frozen build.

The final frozen test103 integration run passes **2,322 assertions**, **400
saved-continuation frames**, and **480 exact replay frames**, with source,
original game-archive, and fixture hashes unchanged during the run. The separate
asset-free dirty-grid regression passes **2,423 assertions**
(`validation/eud-redraw-unit103.json`). These counts exclude the failed exploratory
run that exposed and then fixed the missing public-save validation guard.

This is a portable invalidation contract, not arbitrary Windows draw callbacks,
a Storm transparency implementation, or an exact emulation of renderer-timed
memory reads. It does not admit adjacent screen-surface pointers. Bounce Ball
must still pass its unchanged original-map execution and playthrough tests before
being called compatible; bypassing one address is not proof of a working map.
