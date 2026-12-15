# Canonical text and raw technology bytes in test96

The four uploaded co-op maps initially failed while reading `0x00641598`, the first byte of status row 12 in the classic `13 × 218` byte text buffer. Their compiled startup code deliberately nulls the first-free-CUnit pointer, attempts to create a Marine, and reads the resulting allocation error to detect the game language. This is the `f_raise_CCMU`/locale sequence in eudplib; returning permanent zero bytes would hide a missing native operation.

The adapter now retains a canonical text buffer and next-line index for each executing owner. Native allocation failure writes the imported `rez/network.tbl` message into row 12. Temporarily clearing `0x00628438` genuinely prevents native allocation without consuming a unit slot; restoring the original virtual pointer removes the temporary read shadow. Allocating through an arbitrary changed nonzero pointer still fails explicitly.

`0x00640B60` text bytes and `0x00640B58` next-line index support bounded, masked reads and writes. Standard DisplayText/transmission actions populate the canonical rows; direct status-row writes and clears update status presentation at the trigger boundary. Local placement feedback stays outside synchronized text memory. Save schema 9 retains canonical bytes and indices, including native errors produced during map loading before VM initialization. The two alignment bytes after the final row remain zero. The companion text-refresh adapter now publishes direct edits to all13 rows, resolves live STR text in the same trigger pass, and preserves canonical expiry deadlines; see EUD_TEXT_REFRESH96.md for presentation, synchronized chat, timing and replay coverage.

Messages use the actual installed table. For example, the tested classic table's allocation error is “Cannot create more units.” This code does not substitute a Remastered phrase to force a particular locale-detection branch.

## Training bootstrap: preserve PTEx bytes

Training next failed at an impossible address, `0x9A73D8A0`. An isolated trigger trace showed that its Storm pointer read was correct, but a following obfuscated addition used `0x01010101` where the compiled map expected its original random PTEx bytes. Euddraft's freeze code deliberately puts random bytes into Brood War upgrade/technology maximum and starting tables, copies those bytes as obfuscation data, and later restores the original gameplay values. Normalizing PTEx to C++ `bool` destroyed that data before startup.

Native technology availability and researched tables now store `uint8_t`. CHK loading preserves the selected per-player/global byte, and the four EUD technology ranges expose the exact bytes. Native research/spell gates continue to test nonzero values, and normal research completion writes 1. The save format already stores these fields as one byte, so ordinary older saves retain their meaning. This fix applies to all maps using raw technology bytes and contains no Training-specific key or address exception.

## Reproduction

Run `tests/run_eud_text96.py --data CORE_DIRECTORY --map 'Training(PVE).scx'`. The focused test compares all 12 × 44 imported technology pairs with the source PTEx section, checks native nonzero gates and all four classic/Brood War EUD ranges, exercises masked writes, and checks canonical text rows, index bounds, status clears, forced allocation failure, restored pointers and save continuation. Original-map smoke, replay and viewpoint tests are maintained separately in `run_eud_maps96.py`.

## Primary references

- [Teippi `chat_messages` declaration](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h): `0x00640B60`, 13 rows of 218 bytes.
- [EUD Book DisplayText layout](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/DisplayText.md) and [next-line index](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/NextDisplayTextLine.md).
- [eudplib locale detection](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/string/locale.py) and [CCMU probe](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/string/cpprint.py).
- [euddraft freeze obfuscation](https://github.com/armoha/euddraft/blob/50ed1bc2177777273b60f03f53971e450b0db82d/freeze/trigutils.py): `BackupOrigPUPx`, `getObf`, `ObfuscatedAdd`; [Storm map-handle calculation](https://github.com/armoha/euddraft/blob/50ed1bc2177777273b60f03f53971e450b0db82d/freeze/mpqh.py).
