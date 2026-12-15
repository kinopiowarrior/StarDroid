# Poker Defense: separate safe-slot copy

`PokerDefense7SOLO-SafeSlots-test117.scx` is a **safety repair**, not an implementation of the missing slot reels. Import this separate file and start a new match. Its filename identifies it in the map list; the original internal title and briefing text are retained. The original uploaded map, the community map collection, and existing saves are not overwritten.

The repaired solo map displays its existing “Slots are disabled solo” message and returns the same Token to the reward area when it approaches the slot entrance. It does not consume or replace the Token and does not create a reward. If the return area cannot accept the Token, the slot admission actions remain disabled, so a failed return cannot start the broken slot transaction. The Token can still receive ordinary movement commands.

The original map's missing reel producer remains unidentified. This repair does not invent cards, payouts, Windows execution, or replacement terrain. The black terrain strips remain the authored unwalkable void documented in `POKER116.md`.

## Exact changes

The decoded CHK retains its original length and differs at exactly six bytes:

| Raw trigger | CHK byte offset | Before → after | Effect |
| --- | ---: | --- | --- |
| 195 | 548426 | 6 → 4 | Enable existing denial text |
| 195 | 548458 | 22 → 20 | Enable existing Token return |
| 195 | 548490 | 6 → 4 | Preserve the denial trigger |
| 196 | 550826 | 20 → 22 | Disable slot admission movement |
| 196 | 550858 | 4 → 6 | Disable first slot-start switch |
| 196 | 550890 | 4 → 6 | Disable second slot-start switch |

For the map's original one-human roster, these are runtime trigger indices 112 and 113. Trigger 195 was disabled in the supplied map; enabling it is an explicit safety repair, not a claim about the author's intent. All terrain, strings, units, locations, other trigger bytes, and protected trailing data remain byte-identical after decompression.

This protected archive derives initialization keys from its MPQ header and overlapping block table. A normal archive rewrite fails even with an unchanged CHK. The repair therefore retains the original 794,400-byte file length, header, hash table, scenario block metadata, sector offsets, and all compressed sectors except 133 and 134. A deterministic binary PKWARE DCL encoder preserves the needed compressed prefix and emits normal end markers. Unused bytes after those markers restore the overlapping block-table cipher state. The resulting archive differs in 363 bytes; its SHA-256 is `cbae48618f1091cc1fe2d46fbe38a0b68a574f7afe9e9ee3c62effcadd1bd3d5`.

The original map SHA-256 is `15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37`. The repair refuses any other input. It also verifies the exact decoded six-byte difference, normal DCL end markers, preserved protector metadata reads, and an exact native-reader reopen before writing its output.

## Reproduction

Run from the source directory with a C++17 compiler and Python 3. No game data is needed to produce the repaired copy:

```sh
python3 scripts/prepare_native.py
mkdir -p build-native/poker117
g++ -std=c++17 -O0 -g0 -Inative-engine tests/native_mission_extract.cpp -o build-native/poker117/extract
python3 scripts/repair_poker_slots117.py '/path/to/[EUD]PokerDefense7SOLO.scx' '/path/to/PokerDefense7SOLO-SafeSlots-test117.scx' --extractor build-native/poker117/extract --audit /path/to/poker117-map-audit.json
```

Choose new output and audit paths. The encoder takes roughly one to two minutes on the validation host. Its implementation and fixed code tables are included in `scripts/poker_dcl117.py`; no private compressed-sector files or external compression package are required.

Run the native gameplay checks with caller-owned game archives:

```sh
python3 tests/run_poker117.py --data /path/to/core --original '/path/to/[EUD]PokerDefense7SOLO.scx' --repaired '/path/to/PokerDefense7SOLO-SafeSlots-test117.scx' --map-audit /path/to/poker117-map-audit.json --compile-lock /tmp/poker117-compile.lock
```

`validation/poker117.json` is the acceptance record. It distinguishes `safeFixValidated`/`mapSafe` from `slotMachineOperational` (false), binds the original and repaired files and complete native sources, and records strict-error execution, repeated entry attempts, blocked return placement, both timing profiles, the original one-human network context, normal card/round behavior, and exact save roundtrips. The blocked-return fixture exists only in the test process. Host validation does not establish a full map playthrough or physical multiplayer-device behavior.
