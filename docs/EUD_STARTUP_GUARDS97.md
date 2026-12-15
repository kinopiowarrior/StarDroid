# Remaining original-map startup failures

This is read-only diagnosis of the unchanged originals and the `third97` failure dumps. It does not change production behavior or count any of these maps as passing. Input provenance is in `tests/eud_maps97_sources.json`; [the diagnosis receipt](../validation/eud-startup-guards97.json) pins the inspected original MPQs, extracted CHKs, live STR bytes and state dumps by SHA256. Its companion `tests/inspect_eud_startup_guards97.py` reproduces the comparisons without running the uploaded executable.

## God Tower Defense: missing host identity

At frame 2, trigger `0x19C1FC28` reads `0x006D0F78`. This is the first four bytes of the 25-byte **host name**, not the map title or room title. The packed [`GameData` declaration](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/game.h) places the room title at offset 4, host name at offset 52 and map title at offset 77. The pinned 1.16.1 executable's `0x004DE9D0` routine copies the 141-byte structure from `0x006D0F44`; this independently confirms the structure base and following roster boundary.

The adapter currently exposes the synchronized room title at `0x006D0F48`. Supplying it again as the host name would be incorrect. The replay writer also currently repeats the room title into the separate host-name field. A complete correction needs shared host identity from the lobby, including changed host slots and restored sessions, with corresponding save/replay handling. The current viewer's `rep.player_name` is local and cannot supply this canonical value. That work is deferred; this original remains blocked.

## God Tower Defense5 and Personal Wall Defense VT5: literal zero reads

Both failures are a literal `Memory(0, Exactly, 0)` already present in the original CHK's STR payload. All 20 condition bytes are identical in the live failure snapshot. Each original contains exactly one instance of this condition. The earlier diagnostic description of a **derived or corrupted null pointer was not established** and is superseded by this evidence.

| Original | Failing trigger | Preceding loop condition | Observed loop value | True branch |
|---|---|---|---|---|
| God Tower Defense5 V0.10 | `0x19AC8D4C` | variable `0x1962C6D8` at most 3 | 4 | reset node `0x19CD31F0`, then Defeat at `0x197CCF08` |
| Personal Wall Defense VT5 | `0x19421600` | variable `0x19240994` at most 4 | 5 | reset node `0x1944C3C0`, then Defeat at `0x19473E98` |

The preceding loop's false successor is the failing condition. The zero-read condition's true successor resets its branch and executes ordinary trigger action 2, Defeat. Its false successor continues into a routine referring to the room-title and host-name addresses. These are concrete payload relationships; they do not establish whether the literal zero read is an intentional compatibility guard, an unpatched compiler placeholder, or a consequence of missing earlier behavior.

For the uploaded executable with SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`, static inspection of the Deaths getter `0x00460380` shows this player/unit pair reaching `0x00460446` and the direct dereference at `0x0046044C`. Its address calculation is `0x58A364 + 4 × 0xFFE9D727 + 48 × 0`, wrapping to zero. No valid canonical object at address zero has been demonstrated.

These remain **unresolved authored startup conditions**, not a verified native engine defect or a specifically identified unsupported extension. There is no justified bounded adapter fix yet. Returning invented zero bytes or bypassing the Defeat branch would alter authored behavior and is not implemented. All three maps remain blocked in the final corpus report.

## EUD Survive1.2: explicit single-player rejection

This separate case is an authored restriction rather than an unresolved adapter error. In the original `cVp94t9G-EUD Survive 1.2.scx`, zero-based TRIG record **448** belongs to Force1 and has exactly these conditions:

- Elapsed Time is exactly 2.
- Force1 brings at most one unit of type215 to location7.

Its actions are Comment string509, Display Text string510, then Defeat. String509 is `싱글 플레이 불가능` (single play is not possible); string510 displays the same warning with color and layout controls. Location7 is `(320,5728)` through `(352,5880)`. Original UNIT records10–14 place one type215 marker inside it for each human owner0–4, all assigned to Force1. An additional marker belonging to owner7 lies outside this rectangle.

The solo test keeps human slot0 and closes slots1–4, so those four players' placed markers are not created. The authored at-most-one condition consequently applies. The final solo attempt ended at frame32 with Defeat, before movement or a saved continuation; it is explicitly excluded from solo gameplay coverage. This does not justify bypassing the trigger. Passing evidence for this map is scoped to the separately exercised multiplayer session and human viewpoints.

`work/eevee97/inspect_survive_mode97.py` independently verifies the original condition/action bytes, Korean strings, player setup, marker records and final solo log. Its `survive-mode97.json` receipt pins the original MPQ, CHK, trigger and log hashes. Production and the frozen corpus harness are unchanged.
