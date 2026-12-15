# Canonical player metadata

Training's real-map probe reads the high byte of `0x0057EEE8`, the first byte of
player 1's name. The complete classic PlayerArray has twelve 36-byte records at
`0x0057EEE0`; its layout is independently documented in the
[EUD Book](https://armoha.github.io/eud-book/) under Active Player Structures.
The caller-owned retail executable accesses controller bytes with the same
36-byte stride (for example, `0x0045AEBE` through `0x0045AEC8`).

| Record offset | Source |
| --- | --- |
| `+0x00`, four bytes | Native logical player slot |
| `+0x04`, four bytes | Native action/replay participant ID |
| `+0x08`, one byte | Live player controller |
| `+0x09`, one byte | Live player race |
| `+0x0A`, one byte | Live force/team |
| `+0x0B`, 25 bytes | Synchronized participant name, at most 24 bytes plus NUL |

Java supplies the existing synchronized lobby names, or the selected solo
profile, to configured initialization. The canonical names are also written to
the classic replay roster. Names are bounded by encoded UTF-8 bytes without
cutting a multibyte character; they are not replaced by viewer-dependent labels
such as “You” or “Opponent”. Unnamed participants use the native roster's normal
initial name, and inactive slots remain empty.

The EUD interpreter retains these bytes when its first trigger pass initializes.
The complete name arrays are saved and hashed. Replays seed the arrays from the
recorded roster before triggers run. Metadata reads project live simulation
fields, so controller changes are immediately visible without a stale snapshot.

The adapter supports the existing destructive-read shadow convention. Temporary
subtractions do not change controller settings or participant names; they must
be restored before ending the owner's trigger pass. Persistent PlayerArray
writes were unsupported in build96. Build105 admits bounded force/name writes
and uses the actual live consumers; other lifecycle/identity bytes retain this
shadow requirement. See `EUD_COMMON_MEMORY105.md`.

`tests/native_eud_player96.cpp` exercises all twelve rows, masked/name-boundary
reads, temporary shadows, viewpoint independence, actual names through configured
initialization, exact replay-header bytes, saved continuation and replay. Measured
results belong to `validation/eud-player96.json`; actual-map gameplay is reported
separately.
