# Legacy location scratch in Brood War

The original Potatos Defense startup writes a requirement-data pointer to `0x0058D740`. Training reads `0x0058D900`, matching the default output/sentinel address in euddraft's chatEvent plugin. Both addresses are in the 1,280-byte **vanilla location table**, not UPRP unit properties or the active Brood War location table.

Primary references:

- [EUD Book: VanillaLocationTable.md, commit fb21c468f412ec41a61ec0b5b920516efae7eaaa](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/VanillaLocationTable.md) documents 64 records of 20 bytes at `0x0058D740` and states that the table is unused in the expansion.
- [eudplib test_datadumper.py, commit 979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/tests/test_datadumper.py) uses `0x58D740` as scratch while copying requirement data.
- [euddraft chatEvent.py, commit 50ed1bc2177777273b60f03f53971e450b0db82d](https://github.com/armoha/euddraft/blob/50ed1bc2177777273b60f03f53971e450b0db82d/plugins/chatEvent.py) defaults to `0x58D900`, checks for a `-1` reinitialization sentinel, then clears the output before scanning chat.

Static inspection of the caller-provided **1.16.1** executable (`StarCraft(1).exe`, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`) places this block in the zero-filled virtual tail of `.data`: image base `0x400000`, section RVA `0x10C000`, raw size `0x10000`, virtual size 1,906,324. This establishes fresh-process loader backing, not a runtime memory dump. The separate earlier upload named `StarCraft.exe` is version 1.15.2 and is not used as 1.16.1 evidence.

The adapter allocates one fresh, zero-initialized 1,280-byte arena per game and preserves all authored writes. It intentionally does not carry memory residue from another match in the original executable's process. Reads and masked writes are bounded to aligned DWORDs in `[0x58D740,0x58DC40)` and are enabled only for expansion games. Classic-mode access remains unsupported until its active-table initialization is established. No other unknown addresses gain fabricated zero backing.

Schema 9 saves and lockstep hashes include the complete arena. Older snapshots initialize it to zero. Restore validation rejects nonzero data outside an initialized expansion EUD game. Native UPRP records, active locations, and the neighboring switch table remain independent.

`tests/run_eud_legacy96.py` verifies every DWORD, the two authored uses, masked and byte writes, both boundaries, isolation from live gameplay fields, save/restore, hash participation, and reset between games.
