# EUD archive metadata, build 95

Some legacy compiled maps derive their trigger decryption key from the original MPQ header and tables. Build 95 exposes a bounded virtual Storm archive so those triggers can read the same bytes. This does not load Storm.dll or execute x86 instructions.

The immutable archive context contains the original 32-byte header and every decrypted byte of the hash and block tables, including locale/platform fields, padding, and table entries that the ordinary MPQ reader does not use. The combined context is limited to 16 MiB. The source map is never rewritten. A block-table offset of zero is intentional in some freeze-protected maps: its decoded bytes must be retained even when they resemble unrelated file data.

| Virtual address | Meaning |
| --- | --- |
| `0x004FE544` | Storm `SStrLen` import, value `0x15021A00` |
| `0x1505ADFC` | Current map handle, value `0x30000000` |
| `0x30000130` | Header pointer, value `0x30001000` |
| `0x30000134` | Block-table pointer, value `0x33000000` |
| `0x30000138` | Hash-table pointer, value `0x31000000` |
| `0x30001000` | Original MPQ header, 32 bytes |
| `0x31000000` | Complete decrypted hash table |
| `0x33000000` | Complete decrypted block table |

These are virtual numeric addresses, never host pointers. Reads outside the exposed regions fail with the EUD address diagnostic. Archive context participates in EUD game identity and is recorded in build 95 replay metadata, so a replay does not depend on reconstructing the original archive layout from its embedded CHK.

Legacy `f_dwread_epd` reads a word by subtracting its set bits and then restoring the original value. The related `f_dwread_epd_safe` uses comparisons and does not alter its source. Freeze uses both forms: safe reads for archive pointers and headers, and destructive reads for its block-table sampling. The runtime therefore permits temporary writes to these read-only virtual values through an isolated shadow; it requires restoration before the player trigger pass ends or yields. The same rule permits destructive reads of elapsed frame counter `0x57F23C` without changing the simulation or replay timeline. A lasting write remains unsupported.

`validation/eud-archive95.json` records 867,888 address, byte, and bounds checks over five original maps and six generated archives. An independent Python decoder matches all 11 original headers and decrypted tables. These metadata tests alone do not establish that a protected map's entire game runs; runtime and original-map reports cover that separately.

Primary implementation references:

- [euddraft freeze key calculation](https://github.com/phu54321/euddraft/blob/c1169e19c896b494c28436d148bf8a05fa2214a2/freeze/keycalc.py) and [Storm pointer traversal](https://github.com/phu54321/euddraft/blob/c1169e19c896b494c28436d148bf8a05fa2214a2/freeze/mpqh.py).
- [Pre-EUDX destructive memory readers](https://github.com/phu54321/eudplib/blob/8d23272a7105b75e0367bc4596536791f5686b3c/eudplib/eudlib/memiof/dwepdio.py) and [non-destructive safe readers](https://github.com/phu54321/eudplib/blob/8d23272a7105b75e0367bc4596536791f5686b3c/eudplib/eudlib/memiof/safedwmemio.py).

The downloaded reference hashes are `351c4587bb7d14a4d3d935460822f862f13a26ccf333c20582d0c3353cac7b04` (`keycalc.py`), `e9a0d57f8be217ac6e5e426cf50164096f61958f3ee0cb068d57e021a12d10f0` (`mpqh.py`), `74fc56050159ccd5edc5852f9757c6de69c20a2711f3d3b4e9013411ee68e36f` (`dwepdio.py`), and `581a554b12cab6390e78180bc38f6f2d8e3254e761a304d1f3b5a545eb1a358f` (`safedwmemio.py`).

## Trigger-list controller representation and remaining Eevee gap

The controller at `0x51A280 + 12*player` is a Storm `TSList`: a link offset
at `+0`, followed by an eight-byte `TSLink` terminator at `+4`. The terminator's
previous field holds the tail, and its next field at `+8` holds the head.
The first allocated node's previous link points to the terminator at `+4`,
not to the address of the head field at `+8`. Empty lists retain a self-linked
tail and a complemented terminator pointer as their head.

This follows the executable insertion and initialization algorithms in
[Storm TSList](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSList.hpp)
and [TSLink](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/list/TSLink.hpp),
and agrees with the explicit `prevptr=pts + player*12 + 4` synthesized by the
[historical eudplib finalizer](https://github.com/phu54321/eudplib/blob/54b15c04964624a67121b0264d37b45279af2f56/eudplib/maprw/injector/injFinalizer.py).
The VM fixture checks this independently for every allocated player list.

An earlier dump of the unchanged `xk9hpy5k` map failed at `0x0051ABD0`, from
payload trigger `0x1945CB3C` for player 1 on frame 2. Its captured state contains
original trigger starts
`0x10000000, 0x10083B00, 0x10107600, 0x1018B100, 0x1020EC00, 0x10292700,
0x10316200, 0x10399D00`. Its iterator follows the first original trigger's previous
pointer and then reads a trigger flags field at `+2376`.
[Historical EUDLoopList](https://github.com/phu54321/eudplib/blob/8d23272a7105b75e0367bc4596536791f5686b3c/eudplib/eudlib/utilf/listloop.py)
confirms the initial dereference of its header argument followed by next-link
traversal. The corrected terminator pointer makes that first flags address
`0x0051ABCC`; it remains outside the verified virtual data regions. Exact backing
bytes and their meaning have not been established, so correcting the link does
not establish this map's playability. The adapter still fails explicitly on
unknown memory. It does not invent zero-valued fields, rewrite the payload, or
claim that this map fails in the original game.
