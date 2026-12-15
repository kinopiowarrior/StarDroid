# Stock command-button backing

The co-op maps assign button set 19 six buttons at `0x00517C10`, the original Vulture command list. This pointer is outside scenario STR/TRIG storage but is valid stock data. The adapter now resolves it against the exact numeric BUTTON/BUTTONSET baseline from the caller-provided 1.16.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. The executable is inspected as data and never executed.

The bounded baseline contains the BUTTON records in `[0x515BE8,0x5187E8)` and 250 twelve-byte BUTTONSET records in `[0x5187E8,0x5193A0)`. Each BUTTON contains its slot, icon, requirement/action callback identities and arguments, and enabled/disabled label IDs. All stock pointers/counts were checked against the record region. The largest original count is 13; the only connected-set pairs are 16→1 and 19→2. Its 14,264 numeric bytes have SHA256 `f6c8b46d5ad6a0bb97b8331c2649b627c855ae6a09adc0b0d297ed57741c406b`.

Metadata reads inherit original counts, pointers and connected IDs. Masked writes operate on that baseline, and restoring an original value removes its sparse override. Untouched original sets retain the existing native cards. Changed stock aliases and explicitly requested stock submenus must pass the same callback/argument validation as scenario-authored lists; their actions use native game commands. There is no execution or blind acceptance of callback addresses.

Stock BUTTON bytes currently allow read-only subtract/restore operations. Persistent changes to original record bytes remain unsupported and are rejected; authored scenario-memory records remain mutable as before. This is separate from pointer/count overrides and does not silently discard changed records.

The focused test compares all baseline DWORDs against the caller's executable, checks sparse and partial metadata writes, exercises the actual co-op Vulture alias, lays a real Spider Mine and consumes its charge through native dispatch, and checks bounds, save/restore and presentation purity. Callback additions have their own focused coverage.
