# Live text memory and display deadlines

EUD text now reaches the HUD from the current native text rows on every poll.
Direct edits and clears therefore update an existing message without requiring a
new DisplayText event. The Java CHK string cache remains the source for ordinary
maps and briefings. EUD DisplayText and Transmission resolve the live STR/STRx
bytes immediately, including a string changed earlier in the same trigger pass.
Transmission events still run the existing portrait and voice queue; their text
is not appended a second time by Java.

| Classic address | Canonical source |
| --- | --- |
| `0x00640B24`–`0x00640B54` | Thirteen unsigned millisecond expiration deadlines |
| `0x00640B58` | Next DisplayText row |
| `0x00640B60`–`0x00641671` | Thirteen 218-byte text rows, plus two fixed alignment bytes |

Each of the eight trigger owners has independent synchronized rows, deadlines
and index. Rows 0–10 form the ordinary display ring. Row 11 has a separate
bounded upper-right presentation; row 12 uses the command/status presentation.
The snapshot includes empty ordinary rows so a direct `printAt` update retains
its vertical slot. The HUD clips ordinary text to its existing message area and
wraps/clips row 11 inside the available upper-right area. This portable layout
does not claim retail pixel-perfect font metrics or line wrapping.

## Timing and preservation

Retail 1.16.1 uses `GetTickCount()` milliseconds. The portable deterministic clock
is `uint32_t(current_frame) * 42`: the same 42 ms per-frame conversion already used
by the port's text/portrait presentation. This is an explicit simulation-time
approximation, not an emulation of each device's wall clock. It keeps peers,
saved continuations, replay playback and replay seeking consistent. Expiry runs
after the native frame increments and before that frame's unit/trigger work,
including for currently inactive trigger owners.

The default text duration is `max(4000, 50 * encoded_byte_count)` milliseconds.
Transmission text lasts at least its native transmission duration. Imported
network/status errors use 7000 ms. Newlines and form feeds split the message;
carriage returns and color/control bytes remain in canonical memory. Each row
stores at most 217 text bytes plus a terminator. Short writes preserve old bytes
after the new terminator, matching a C string.

Direct memory edits do not reset a deadline. Maps can explicitly read and write
the deadline dwords, including masked writes. Expiration follows the signed
modular comparison used by retail and clears only the first byte of a row.
Canonical deadlines survive VM initialization, save/restore and hashing.
Schema 8 and older saves migrate missing deadline fields to zero.

The UI receives bounded ASCII hexadecimal rows through text query 16, then uses
the existing strict UTF-8 / selected legacy-codepage decoder. Querying the text
does not modify synchronized state. An unsaved UI-only sequence tag distinguishes
canonical row-12 events from local placement/command errors: canonical status
uses its native deadline, while local feedback keeps the existing short UI timer.
Restore discards abandoned transient status and reprojects the canonical row for
the final local/network/replay viewer.

## Framed gameplay chat

EUD maps can inspect actual gameplay chat through these same rows. Local chat is
enqueued as extended command **211**, one length byte and at most 180 UTF-8 body
bytes. The sender identity comes from the authenticated frame's player slot and
the synchronized PlayerArray roster, never from chat text or a UI label. The
command is consumed in the ordinary ordered simulation batch and is recorded
in the replay. The existing out-of-band room `CHAT` message still feeds the room
log; receiving it does not write canonical EUD memory or enqueue another command.

Retail format string `0x00504308` is `%s:%c %s`. Routine `0x0048D270` selects
control byte 7 for the sender's own recipient and 2 for other recipients; the
7000 ms chat deadline is assigned at `0x0048D451`. The adapter constructs this
format separately for all eight canonical recipient buffers and advances their
existing text rings. A 24-byte name plus separator/color/space and the bounded
message fits in one row without dropping the command body. The outgoing API
clips at a complete UTF-8 boundary; framing, execution and replay validation reject
empty, malformed UTF-8 or control-bearing bodies. Chat does not count as gameplay
actions/APM. Spectators and ordinary maps cannot enqueue this EUD input.

Command 210 remains the existing debugging/cheat opcode and is still rejected
by network and replay validation. New 211 replay records require the StarDroid
rules footer and UMS mode. Classic command 92 remains unchanged; this extension
does not claim compatibility with legacy replay chat that the engine previously
discarded.

## Static reference and verification

The supplied executable was inspected as data and never executed. Its SHA-256 is
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`, matching the
independent developer baseline in
[NiteKat/bw116inputfix](https://github.com/NiteKat/bw116inputfix/blob/6044b5e605026459ba28b4323cf95a8f4c166f52/README.md).
This is a baseline match, not an official Blizzard signature. No executable or
original game assets are bundled by this implementation.

The relevant 1.16.1 static routines are:

- `0x0048CC70`: expiration over thirteen rows; signed deadline comparison and
  first-byte clear.
- `0x0048CCB0`: 7000 ms error/status deadline.
- `0x0048CDD4`: row deadline assignment.
- `0x0048CF20`: duration added to `GetTickCount()` before text insertion.
- `0x0048CF72`: eleven-row render ring; empty slots still advance vertical position.
- `0x0048D000` and `0x0048D055`: separate row-12 and row-11 presentation.
- `0x004C51D0`: encoded-byte text duration calculation.
- `0x004C79C2`: transmission text duration lower bound.

`tests/create_eud_text_refresh96.py` creates an original CC0 map with a live STR
write immediately followed by DisplayText and Transmission. The native test
checks same-pass lookup, direct row changes, blank/control rows, all owners,
masked deadlines, exact expiration, wraparound, save continuation and 120 replay
frames. The Java test compiles production presentation code and checks byte
decoding, refresh/clear, bounded payload rejection, special rows, voice/portrait
queueing and retained non-EUD behavior. Results are recorded in
`validation/eud-text-refresh96.json` and
`validation/eud-text-refresh96-java.json`; a source-stability failure is not a
passing final-build receipt. Actual downloaded-map outcomes are reported
separately. These host checks do not imply a physical Android playthrough.
