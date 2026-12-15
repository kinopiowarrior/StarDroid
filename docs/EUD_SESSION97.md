# Session data and virtual clock in test97

Three bounded readonly views address observed GodTower4, GodTower5, WallDefense and Eevee reads. Legacy destructive readers can temporarily shadow these words, but must restore them before a trigger pass or save completes.

| Address | View |
|---|---|
| `0x006D0F48`–`0x006D0F5F` | The native room title, exactly 24 bytes, truncated or padded with zeros |
| `0x0051CE70`–`0x0051CE8B` | Seven frames-per-turn entries: the native network scheduler's four-frame batch, or one frame for solo play |
| `0x0051CE8C` | Negative unsigned 32-bit virtual time: `0 - uint32(current_frame * 42)` milliseconds |

## Room title and turn scheduling

The primary [teippi GameData structure](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/game.h) places a 24-byte game name after a four-byte save-time field. In the exact inspected executable, `0x004DE9D0` reads this structure from `0x006D0F44`; therefore the room title begins at `0x006D0F48`. It is shared session metadata, not a viewer-local recorder name.

The native replay writer previously wrote its misleadingly named `player_name` field at header offset 24. It now writes `rep.game_name` there, and playback restores those exact 24 bytes before running triggers. The EUD hash covers the same padded prefix; an unrecorded suffix does not alter simulation identity. Existing saves already serialize the title, so no new state field is needed. The unrelated header fields are not exposed by this adapter.

Retail `0x004D92A0` derives its seven frames-per-turn values from the network provider's turn frequency and the selected frame interval, with a minimum of one. `ProgressTurns` at `0x004D9550` consumes them. This port has a fixed four-frame lockstep batch independent of presentation speed. Both the native scheduler and the EUD view use `native_network_turn_frames97`; the adapter reports the actual native behavior instead of inventing a Windows provider frequency. It does not claim identical batching to every retail provider.

## Clock semantics and limits

The exact inspected executable calls `KERNEL32.GetTickCount` through IAT entry `0x004FE0C4`, negates the returned DWORD at `0x004D9266`, and stores it at `0x0051CE8C`. The main loop later adds a new tick sample and refreshes the field after its 10 ms elapsed-time check. This is local wall-clock state in retail.

The portable EUD ABI deliberately uses a **canonical virtual game clock**, at 42 ms per simulation frame, matching the existing deterministic trigger-text clock. It advances when the simulation advances, freezes when simulation is paused, wraps as a DWORD, and is independent of device scheduling, replay playback rate and local speed controls. It is not exact Windows uptime or physical elapsed-time emulation. Maps relying on absolute boot time, real-world synchronization, subframe timer sampling or pause-time progression can still behave differently.

Eevee's observed frame-438 path contains a 32-node destructive bit reader that copies the entire timer word into authored payload memory. The retained evidence verifies that exact chain. Later consumers are self-modifying, so this inspection does not establish every timing assumption or prove a full Eevee playthrough. The original-map harness must separately establish how far gameplay progresses.

## Verification

`tests/inspect_session97.py` verifies twenty instruction witnesses, the imported clock function, and optionally the observed Eevee bit-reader chain against the caller-provided 1.16.1 executable SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. It never executes or distributes the executable.

`tests/native_eud_session97.cpp` compares title bytes with the actual native replay writer, including all 24 nonASCII bytes, tests padding/truncation and canonical hashing, checks actual native batch consumption, exercises readonly shadows and save rewind, checks clock wraparound and pacing independence, and compares 360 replay frames across three viewpoints.

```sh
python3 tests/run_eud_session97.py --data CORE_DIRECTORY
python3 tests/inspect_session97.py --exe STARCRAFT_EXE --output REPORT_JSON
```
