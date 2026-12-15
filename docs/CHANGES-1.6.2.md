# StarDroid 1.6.2

Android version code: **128**.

- Added RAR4/RAR5 imports for game data, campaign/media packs, maps, replays and Remastered graphics, including solid and multipart archives.
- File pickers now accept multiple RAR parts together. Selection order does not matter; missing or duplicate parts produce a clear error.
- Remastered import accepts `.build.info` selected separately from the archive containing `Data`.
- Replay import now accepts ZIP/RAR collections as well as individual `.rep` files, with progress and a final result.
- Added bounded archive staging, integrity checks, safe-path checks and cleanup. Game-data replacement can recover after an interrupted commit.
- Retained existing direct-file and ZIP imports, graphics features, gameplay fixes, saves and settings.

[Import guide](IMPORTING-ARCHIVES.md) · [Remastered setup](REMASTERED-GRAPHICS.md)

Password-protected RARs and self-extracting RAR executables are unsupported. Select all parts of a split archive together. The original StarCraft `Install.exe` MPQ format remains supported.

The gameplay engine, save format and multiplayer simulation protocol are unchanged from 1.6.1. No game assets are included.

Validation covers synthetic RAR4/RAR5 and ZIP/ZIP64 archives, map/replay consumers, content replacement, Android document-provider adapters, both Android ABIs, and a complete 54-part graphics import compared by hash with independent extraction. These are host and build checks; physical Android import behavior still needs device testing.
