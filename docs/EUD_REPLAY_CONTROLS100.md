# Replay command callbacks in test100

The three stock replay requirements and three stock replay actions now have
native semantic handlers. The callback inventory recognizes all 67 stock
requirement identities and 59 of 60 action identities. The remaining action is
PlaceCOP, which depends on the unimplemented capture-the-flag lifecycle.
Identity coverage is not a measure of complete EUD or map compatibility.

| Callback identities | Behavior |
| --- | --- |
| `4DEAC0` / `4DF2C0` | Controlling replay viewer can toggle play/pause. |
| `4DEAF0` / `4DF260` | Speed-up is hidden while paused or at speed 6 / multiplier 16. |
| `4DEB40` / `4DF300` | Slow-down is hidden while paused or at speed 0 / multiplier 1. |

The requirements return disabled zero outside playback or for a noncontrolling
viewer, matching the original requirement functions. A live-game action has no
simulation effect: the original packet consumer at `4BFA60` also ignores replay
controls outside playback. No arbitrary executable callback is invoked.

The action handlers encode the original ten-byte replay-control packet `0x56`:
one opcode byte, one pause byte, a little-endian speed-index DWORD and a
little-endian multiplier DWORD. Its portable receiver accepts indices 0–6 and
power-of-two multipliers 1–16 atomically. This is bounded local playback routing,
not the original Storm networking transport. Invalid local packets fail without
partially changing playback state.

Playback pause, speed and multiplier share one native state with the Android
panel. The existing panel cycle remains 1x, 2x, 4x, 8x; keyboard `+`/`=` and `-`
use the stock callback speed ladder. The rate button is twelve pixels wider so
the original small font can display slower labels such as `0.25x`. Local pacing
continues to use the port's fractional wall-clock accumulator and per-draw frame
budget. The original application's integer-millisecond timing and network
transport are not emulated here.

These values do not enter simulation saves, lockstep hashes, recorded gameplay
input or synchronized EUD memory. They survive both checkpoint seeking and a
full replay reload used when no checkpoint is available. A new replay resets
them. Native stepping itself honors callback pause, so an Android pacing update
cannot accidentally advance a paused replay. Seeking remains possible while
paused.

The Android replay panel still replaces map-authored command-card layouts.
Tests exercise authored callback rows during native playback, but this does not
claim that a map can rearrange the Android playback panel. Reads of the EUD
`isReplay` address continue to use the deterministic recording-time projection;
local playback controls cannot alter trigger behavior.

## Verification

- `inspect_replay_controls100.py` checks 23 static instruction witnesses against
  the SHA256-pinned, user-supplied StarCraft 1.16.1 executable without running it.
- `native_eud_replay100.cpp` checks requirements, transitions, exact packet
  operands, live-game isolation, authored cards, replay hashes and both seek paths.
- `ReplayPacing100Test.java` checks all speed/multiplier combinations, authored
  mid-draw speed changes and the frame budget using the production scheduler.
- `run_replay_controls_ui100.py` extracts the actual Android draw/seek methods
  and exercises their actions and rectangles at three widths. Drawing and JNI
  are stubbed; original-font checks and complete Java compilation are separate.

The CC0 `create_eud_replay100.py` fixture installs three authored replay controls
on the Marine card. They are intentionally disabled in live play. Native tests
record and replay this same map; the downloaded map does not pretend to expose
a custom Android replay panel. These checks are not physical Android tests or
complete community-map playthroughs.
