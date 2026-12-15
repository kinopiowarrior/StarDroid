# Test98 verification plan

This plan records acceptance targets, not completed tests. Test97 remains the
immutable baseline. Test98 receipts must be generated from the final frozen
production sources; historical passing receipts are not evidence for new code.

## Host identity

- A moved host remains the occupant with network identity zero, even when its
  game slot is nonzero. Every peer must expose the same name and host slot.
- The original packed 25-byte host-name view must preserve its terminator,
  padding, little-endian word reads and the boundary shared with the next field.
- A replay must save the canonical host in the host field, separately from room
  and map titles. Playback, seeking and changing the viewing player must not
  replace it with the local player's name.
- New schema11 saves must preserve host identity. Independently generated
  immutable schema8, schema9 and schema10 saves must still load. An old save's
  absent host field needs a deterministic migration, shared across all peers.
- Invalid host-slot/roster input and malformed new snapshots must fail before
  changing the running game. Host metadata must participate in the same state
  identity used for initial network admission and replay/save continuation.

## Custom command cards

- Raw stock-button edits and aliases are shared memory. Unselected aliases must
  not be rejected simply because another card's expanded array overlaps them.
- Snapshot and trigger admission must still enforce finite storage and valid
  native object references. Deferring interpretation must not create unchecked
  pointer access, multiplication overflow or an unbounded row loop.
- Card selection must follow the retail row order, hidden-row behavior, slot
  cursor and sentinel termination. A row that is never consumed must not be
  treated as an executed callback.
- Reached unknown requirements and consumed unknown actions must fail explicitly.
  A hidden action cannot execute. Clicking a stale card after a memory edit must
  use current canonical data or reject it, not dispatch an obsolete action.
- Test save/rewind and rejected restores with aliased cards. Derived byte caches
  must reflect the candidate snapshot, including a same-card pointer/count edit.
- Repeat original Zombie startup and then exercise the relevant selected cards;
  merely delaying its original error does not establish gameplay compatibility.

## Mutable iscript

- Preserve immutable imported bytes and compiled programs. A map's byte edits,
  allocation extent and source pointer belong to its saved world and hash.
- Convert already-running compiled cursors, wait state and return address to
  raw byte offsets without changing behavior. Existing images retain their
  original header identity; new images resolve the current index.
- Read only bounded operands and taken branch targets. Reject malformed code
  explicitly, including unterminated execution and recursive image creation.
- Exercise modified programs, new script IDs, relocated buffers, calls/returns,
  live image allocation, saves, rewinds and replay in the focused suite.
- `run_iscript_parity98.py` compares the complete serialized world after
  normalizing cursor representation on a deep copy. It covers unchanged assets
  during ordinary movement, waves and combat. New images execute Init before the
  next tick's conversion, so this differential does not replace focused raw Init
  coverage. Report actual return-address samples rather than imply call coverage.
- `inspect_iscript_reference98.py` pins instruction bytes for the retail byte
  countdown, selected animation entry and WORD call/return consumers. Static
  witnesses do not establish full retail gameplay equivalence.

## Final regression runs

1. New host/card focused suites, original four blocked maps, independent old-save
   migrations, and callback family assertions. Fix failures before broad runs.
2. `run_ums_network98.py`: new host identity plus retained multi-peer, socket,
   chat, pacing, archive, cache and snapshot tests. Desktop sockets do not count
   as Android Bluetooth or Wi-Fi Direct tests.
3. `run_retained_regressions98.py`: ordinary UMS lab names, research/upgrades,
   selection, carrier commands, light/vision behavior, trigger flow, save,
   lockstep and replay. Optional original audio-map tests are recorded as absent
   unless that exact source is available.
4. `run_retained_eud98.py`: memory sanitizer/input and VM families only.
   Retained suite labels stay historical; the build98 wrapper pins exact inputs.
   Unchanged CUnit/pool suites retain their historical receipts; focused new
   save/lifecycle tests exercise the dependencies touched in this release.
5. Frozen-source original-map matrix: record every original SHA256, actual
   control action, save continuation, exact replay checks and human viewpoints.
   Authored single-player rejection is not a successful solo gameplay profile.
6. Fresh Android builds for each shipped ABI, JNI export check, signature and
   16-KiB alignment checks, clean engine reconstruction and source ZIP manifest.

Native compilation is limited to three concurrent compiler processes across the
team; heavy map simulation is limited to two concurrent runs. The broad runners
wait until production freeze. Binary reuse requires matching recorded source
and binary hashes; an executable with a familiar filename is not sufficient.

The separate map ZIP must contain the exact tested original archives, source
links and hashes, plus plain-language per-map status. It must not contain game
data archives, executables or claim a complete winning playthrough.
