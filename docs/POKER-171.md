# Poker Defense support in build 171

This is bounded compatibility for the original Poker Defense 7.1.4 and 7.1.7 maps. It is not a general EUD implementation or a completed playthrough.

## Startup

Both tested scenario hashes require Modern EUD timing, 64-bit wireframes and strict errors. The app selects that profile for those exact scenario files when no explicit per-map preference exists. The profile is independent of Classic/Remastered artwork. Existing save/replay setup and explicit map preferences remain unchanged.

Before this change, 7.1.7 stopped on frame 2 reading `0x00581EA4`, the ordinary player unit-kill total. Once that view was present, it also requested the building-kill total at `0x00581FF4`. Those are game statistics, not Windows executable callbacks.

## New native views

Six separate tables expose existing authoritative counters:

|Address|Value|
|---|---|
|`0x00581E74`|Nonbuilding losses|
|`0x00581EA4`|Nonbuilding kills|
|`0x00581F04`|Unit destruction score|
|`0x00581FC4`|Building losses|
|`0x00581FF4`|Building kills|
|`0x00582054`|Building destruction score|

Each table is exactly 12 DWORDs. Killer slots9–12 read zero, matching the engine's eight active killer slots; original 1.16.1 code at `0x00488B70` also skips native kill credit when the killer index is 8 or greater. This does not promise support for maps that persistently write arbitrary values to those inactive cells.

The table identities and native update paths were checked against original 1.16.1 instructions at `0x00488B36` through`0x00488BCA`. Reads use the existing scenario totals; score reads include existing SetScore deltas. Legacy subtract-and-restore readers use a temporary shadow. They cannot change authoritative counts, cross a table boundary, save an unfinished read or keep a permanent write. Arbitrary persistent writes remain unsupported.

New matches declare EUD capability 171. Schema 28 saves preserve it, new replays declare engine 171, and multiplayer hashes include its newly visible destruction-score bases. Older native saves and replays retain their previous read behavior and checksums.

## Validation and limits

`tests/run_poker171.py` requires caller-owned game archives and checks the SHA256 of both unchanged original map files. It binds its native executable and report to the source inputs. `validation/poker171.json` records actual bounded outcomes rather than claiming a complete game.

The gameplay harness issues ordinary UI commands: Hold to redraw a card, Move the selector north to accept the hand, and Move the authored quest/control token through its map-authored command card. Version 7.1.7 moves the hand area 32 pixels lower than 7.1.4; this is authored layout, not a missing-unit bug. The 7.1.4 repeated-hand test requires at least two redraws and accepted hands and reaching round 2. The 7.1.7 test requires a real first hand, reward spawning and first-wave execution; it does not claim a cleared wave or round 2.

Save and replay comparisons cover the first hand's input and exact native world/hash continuation through frame 900. They do not prove late-game replay parity. Separate unattended probes may end in a normal map-authored defeat. No map triggers, resources, health or executable callbacks are altered to make gameplay pass; counter fixture mutations are isolated to the separate field-diagnostic mode.

No physical Android device or full-map playthrough is claimed. Unknown memory, unbalanced reads, unsupported persistent writes and native Windows execution remain outside this support.

The separate `tests/run_poker_combat171.py` probe uses ordinary Attack commands to move the two awarded Ghosts within range of the visible lane. Its source-bound result is in `validation/poker-combat171.json`: the original 7.1.7 map reaches round 2 at frame 2400 with two accepted hands, all 30 first-wave Broodlings killed, 30 lives and zero recovered errors. The first wave clears at frame 1588. This combat probe does not claim save/replay parity for the additional combat orders; the main first-hand test covers that separately through frame 900.
