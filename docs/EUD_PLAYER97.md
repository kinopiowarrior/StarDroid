# Initial replay roster in test97

The packed roster at classic address `0x006D0FD1` is now available to EUD readers. Its twelve 36-byte records match the native replay writer's player table at header byte 161. Names use the same canonical, synchronized 24-byte name plus terminating zero already exposed by the active PlayerArray.

This view preserves initial controller, race and force values from the recorded roster. The active PlayerArray at `0x0057EEE0` continues to expose live metadata, including a player who has left. Local labels and the selected replay viewpoint do not change either roster's canonical names.

Because the packed base is unaligned, the first supported DWORD includes the replay template's preceding zero byte at `0x006D0FD0`. The last supported DWORD includes the final name terminator and the first three bytes of player 0's color. The adapter covers these 109 complete words and rejects neighboring addresses and unaligned direct word accesses. Existing byte accessors compose them normally.

The view is read-only. Legacy subtraction and masked bit readers use temporary shadows that must be restored; an incomplete shadow cannot be saved. No writable process-memory pointer is exposed.

Replay loading now seeds initial `rep.players`, active/slot counts and recorded speed from the immutable parsed header before checking the initial world or creating checkpoints. Previously, playback populated the canonical names but left the initial player metadata at constructor defaults. Saves already contain this roster; test97 also validates its byte ranges and hashes its initial metadata independently of live player state.

`tests/native_eud_player97.cpp` retains the entire player96 suite and adds:

- Byte-for-byte comparison against the native replay writer, including all twelve names, the prefix and the trailing color edge.
- Masked destructive reads, restoration, bounds, and initial-versus-live metadata.
- Initial-roster hashing, save rewind and incomplete-read rejection.
- Two configured network viewpoints and three replay viewpoints, with 360 frame-by-frame playback checks.

Run with caller-owned game data:

```sh
python3 tests/run_eud_player97.py --data CORE_DIRECTORY
```

This roster view does not provide arbitrary replay-header writes or compatibility with every external replay format. The separate [session view](EUD_SESSION97.md) exposes the canonical 24-byte room title; other adjacent header fields remain outside these adapters. Numeric player IDs match the engine's native replay writer, which writes the slot index into both ID fields.
