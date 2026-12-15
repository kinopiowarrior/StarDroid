# AI defence composition and clears

Data Rescue's replacement `ZLOx` AI uses `defenseclear_gg` immediately after `scout_with`. The interpreter previously stopped at these instructions. Build 96 preserves separate player-wide defence compositions for all eight `defensebuild`/`defenseuse` categories and implements all four paired clear instructions.

Each list holds twenty 16-bit unit IDs plus one, with zero ending the list. The category order is build GG, AG, GA, AA, followed by use GG, AG, GA, AA. A request appends its units to the first empty slot, stopping at capacity. Quantities above 10 and unit IDs 228 or higher are ignored after consuming the operands. Clear GG/AG/GA/AA empties both corresponding build and use lists for the executing player, including requests from another town thread.

The existing native AI manager uses per-unit production/reservation quotas. Its projection is the maximum count for that unit across the eight lists, combined with a separate per-town floor for explicit guard and skirmish reservations. This retains that manager's production model; it does not reproduce retail's complete threat-dependent weighted selection between build and use lists. List storage, append limits, category identity, player scope, and clear behavior follow the retail instructions.

Schema 9 saves and multiplayer hashes include the complete ordered lists and town floors. Restore rejects invalid unit IDs, holes after a list terminator, negative floors, and aggregates inconsistent with their lists/floor before changing the live game. Older schemas 1–8 retain their saved flat defence targets as unclassified floors because their original category history was never stored. A later category clear preserves those legacy reservations.

Primary references:

- [BWAPI DefenseClear.cpp](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWScriptEmulator/DefenseClear.cpp)
- [BWAPI controller composition lists](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWScriptEmulator/Controller.cpp)
- [PyMS AI command help](https://github.com/poiuyqwert/PyMS/blob/bfc5d3aad0b5614a5aff72c223f8efa00afddfa4/PyMS/PyAI/HelpContent.py)

Exact limits and player scope were also checked without executing the caller-provided retail 1.16.1.1 binary, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Its opcode dispatch table is at 0x45CA0C; clear 27–30 calls 0x4474A0,0x447450,0x447400,0x4473B0. Append 19–26 uses 0x4474F0. Each clear zeroes two 40-byte lists indexed by the thread's player, while append rejects quantities above 10 and fills at most 20 slots.

`tests/run_eud_save96.py` checks all categories, repeated appends, capacity and ordering, invalid arguments, player/town isolation, guard floors, exact save rewind, and malformed snapshot rejection. Its independent unchanged-build 95 exporter supplies a nonzero legacy flat target to verify migration and 240-frame continuation.
