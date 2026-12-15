# Ordered chat editing input (test101)

EUD reads of `0x0068C144` now see the executing trigger owner's recorded chat editor mode. The state travels through ordinary ordered input, snapshots, multiplayer synchronization and exact replays. It never reads the current replay viewer's Android UI.

| Value | Native behavior |
|---|---|
| 0 | Editor closed |
| 1 | Offline editor open |
| 2 | Multiplayer editor open, all recipients |
| 3, 4 | Retail allied/current-recipient modes; native recipient selection is not implemented |

The frontend derives 1/2 from `campaign_ui::network_scenario`, the recorded scenario setting. It does not infer multiplayer from a transient playback/network transport flag. Unsupported recipient modes are rejected rather than silently replaced with 0.

## Retail and exact map evidence

The pinned user-supplied 1.16.1 executable has SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. It was inspected statically, never executed. `tests/inspect_chat_reference101.py` verifies 11 exact instruction witnesses, including byte reads, offline/all-recipient opens, close/init/escape, the network check and the all-recipient filter assignment. Retail writes one byte; the neighboring three bytes are initially zero. Padding is a bounded readonly projection, not a claim that all indirect retail writes have been recovered.

The primary [EUD Book offset page](https://github.com/armoha/eud-book/blob/master/src/offsets/SendMessageType.md) calls this Send Message Type and describes At Least 1 as an open message box. Its 4-byte field width is the EUD read width; the retail UI's direct accesses are byte-sized.

Original `336 Bound 1.01` from scmscx has SHA256 `b071f97ea820f762724c8b657a698c12e3c6f2a024fdbbdf0ecf4fee6a8112b0`; native CHK SHA256 `0c32453bb8ffc0ed36ce98769fc6df0dd4d953aa4574fa1dfb985d6256106441`. Its STRx contains two direct unmasked `Exactly 0` conditions at offsets `0x141698` and `0x1B8698`. The latter is the prior frame 2 blocker. They gate keyboard word `0x596A44` masks `0x100` and `0x10000` (Insert/Delete). Authored Korean instructions say these hide/show the description. No direct SetDeaths writes to this address were found; this is not proof against later self-modification or indirect CurrentPlayer writes.

## State and lifecycle

`state::eud_chat_mode101` is an eight-byte array. Action 212 carries one mode byte; command 42 is the Android bridge. Opening, closing, cancelling, submitting, empty in-game Enter, IME Back, focus/surface loss, input reset and departures update the ordered stream. Action 209 clears keys, pulses and chat editing. Action 211 submitted text also closes editing, preserving queue order. Settled or departed players cannot reopen the editor; close/reset still works after an outcome.

Android callbacks enqueue native mutations onto the render worker. The existing `openChat`/`closeChat` lifecycle is used; lobby and replay-viewer chat do not emit EUD editor records. Repeated taps on an already-open editor do not reset it. A loaded world retains its exact saved simulation input, then the fresh closed Android UI queues a new close event. This is a subsequent input event, not a rewrite of the saved state.

Schema 14 adds the mode array; schemas 1–13 initialize it to zero. The canonical hash contributes a tagged array only when it is nonzero, preserving the old zero-state hash projection. Exact replay engine and multiplayer protocol versions are advanced by the release integration. The readonly address uses existing subtract/restore shadow behavior: masked and destructive arithmetic reads restore exactly, while persistent writes fail at the trigger boundary.

## Verification and limits

`tests/create_eud_chat101.py` creates an original CC0 scene: held Insert adds minerals and held Delete adds gas, only while chat is closed. It also creates an ordinary non-EUD control scene. No downloaded map or game assets are included in those generated scenes.

`tests/native_eud_chat101.cpp` covers owner-independent modes, actual authored hotkey/resource effects, mode/shadow bounds, queued open/reset ordering, submit/cancel, leave/drop after outcomes, checksummed malformed snapshots, save continuation from an open editor, and replay viewpoints in Classic/Modern × solo/multiplayer. `tests/run_chat_lifecycle101.py` runs nine exact extracted NativeSurface methods with bounded UI/JNI doubles. It checks the Android transition ordering separately from the native simulation tests.

These tests do not emulate the Android IME/window manager or certify physical device input. Original maps that branch on local process UI and then synchronize through QC/commands still use the port's explicit owner-based input projection. Supporting this address does not establish completion of all subsequent 336 Bound behavior or generic allied/private recipient UI.
