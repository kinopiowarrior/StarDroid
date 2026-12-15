# CJK interface support in test116

The interface now offers Simplified Chinese (`zh`), Traditional Chinese (`zh-TW`), Korean (`ko`), and Japanese (`ja`) alongside English, Russian, German, Spanish and French. These choices work independently of the imported game files. Game voices and campaign translations still come from the user's files.

Every existing catalog row has all four CJK translations. The original five columns of all 876 test115 rows remain unchanged. Another 24 entries cover current map-information, EUD-control and expansion-filter messages, giving 900 rows and 899 unique keys; the pre-existing duplicate `Command buttons` is identical. Traditional Chinese uses traditional characters and interface terms such as 檔案、資料、滑鼠 and 螢幕. No extra translation library is shipped or required at runtime.

The interface selector accepts common locale aliases: `zh-CN`/`zh-Hans` select Simplified Chinese, `zh-TW`/`zh-Hant`/`zh-HK`/`zh-MO` select Traditional Chinese, and regional Japanese/Korean tags select their matching languages. Automatic selection follows detected game-file language. Explicit selection is saved and stays independent of later imports.

The existing non-EUD map-text language popup now offers seven choices: Automatic, Western European, Russian, Simplified Chinese, Traditional Chinese, Korean and Japanese. Its four rows fit inside the resized popup. EUD options still have no language setting. Map text and font behavior are covered by the separate CJK engine work.

Already-translated captions are recognized before prefix substitution. This prevents repeated draw calls from translating a loanword again, such as German `Import läuft…`. Command hotkeys remain visible where present; a Latin menu mnemonic is not assigned to an unrelated CJK character.

## Validation

Run `python3 tests/run_cjk_ui116.py --java-home PATH_TO_JDK`.

The suite validates every catalog cell, preservation of original columns, repeated translation, filename stability, locale aliases, and shortcut behavior. It compiles the actual `MainActivity` language-selection methods and `NativeSurface` map-text popup methods into host adapters, then exercises saved preferences, callbacks, selection marks, and the popup geometry at 640 and 960 logical widths. EUD language overrides and unknown map-language codes are rejected.

The adapters record popup bounds and callbacks; they are not physical Android rendering. Font rasterization and imported text decoding belong to the separate engine tests. Authentic Chinese, Korean and Japanese game archives were not supplied, so their complete campaigns, audio and menus are not claimed as tested.
