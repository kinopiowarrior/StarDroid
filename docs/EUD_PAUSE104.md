# EUD pause allowances and shared game pause (test104)

The eight bytes at `0x0058D718..0x0058D71F` now back actual multiplayer pause allowance. Writes change whether an occupied human can pause an EUD match. An accepted Pause freezes unit movement, game frames, AI and trigger execution; ordered transport turns continue so another player's Resume can arrive. This has no map-name checks.

## Verified classic meaning

Pinned primary references:

- [eudplib player.py, 979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/scdata/player.py): `remainingGamePause` is an eight-entry byte array at `0x58D718`.
- [Teippi commands.h, 05c006c2f74ad11285c39d37135aed03d1fb8806](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/commands.h) and [commands.cpp](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/commands.cpp): classic Pause is opcode16, Resume17, each one byte.
- [Teippi offsets_funcs_1161.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets_funcs_1161.h): retail handlers are `0x004C0BC0` and `0x004C0B00`. [offsets.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h) identifies the shared paused flag separately from the trigger-pause flag.

The caller-owned 1.16.1 executable has SHA-256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Seven short instruction witnesses are recorded in `tests/eud_pause104_reference.json` and checked by `tests/inspect_eud_pause104.py`; no executable is distributed.

| Retail routine | Observed behavior used here |
|---|---|
| `0x00488750` | Initializes all eight allowance bytes to3. |
| `0x004886E0` | Reads an individual byte. |
| `0x004C0BC9..0x004C0C0F` | An already paused game ignores Pause. Multiplayer requires an active game, human owner and positive allowance. |
| `0x004C0C21..0x004C0C40` | An accepted multiplayer transition decrements exactly one unsigned byte. Singleplayer does not spend this allowance. |
| `0x004C0B09..0x004C0B25` | Resume requires no allowance or identity match to the player who paused. |
| `0x00488810`, `0x004887D3` | Set and clear the shared pause state. |

The engine command entry exists only after game initialization, supplying the retail active-game precondition. Values0..255 are retained exactly; no arbitrary larger memory range is admitted. The two aligned dwords support existing byte, halfword and masked EUD access. Adjacent or unaligned dwords are not accepted by this adapter.

## Ownership and consumers

`eud95.pause_remaining104` owns the eight bytes and `eud95.game_paused104` owns the resulting shared state. Classic ordered commands16/17 go through the actual `actions.h` dispatcher. Multiplayer acceptance requires an occupied human; duplicate Pause never consumes a second allowance. Any valid owner can Resume, including a survivor with zero remaining pauses after the pausing peer departs. Mission trigger pause remains separately owned.

The shared flag stops `openbw_step` before campaign clocks or simulation advance. Network turns still finish their four transport steps and accept later command batches while the simulation frame is fixed. Hashes include non-default allowance/shared-pause state. The state is preserved when the EUD VM initializes for the first time, so a menu pause before the first trigger cannot refill a spent allowance.

Schema17 serializes both fields; schemas1–16 initialize them to3/false. Public save and staged restore reject hidden non-default EUD pause state in an ordinary game. Save continuation covers a moving order suspended before its first simulation step and an ordinary midgame shared pause. Root integration combines this schema17 extension with the palette extension.

Replay validation accepts the classic command widths. Pause and later Resume at the same frozen simulation frame are consumed in recorded order, preserving allowance and the final world. Replay does not reproduce elapsed wall-clock time spent paused. An unmatched pause before later simulated frames produces a clear playback error instead of an infinite wait. A recording ending at the paused frame simply ends there.

## Android and room behavior

For an active **EUD multiplayer** game, menu open/close transitions queue Pause/Resume through native command43 and the existing ordered room command stream. A local menu that stays open after another player resumes does not automatically pause again. A denied pause leaves simulation running and reports `No pauses remaining`. Shared state is exposed through value54 and allowance through value55; the HUD/input layer sees the shared pause.

`RoomMatch` keeps transporting commands while the engine is shared-paused. Its status can show Paused without activating the old transport pause. Android background/lifecycle suspension still uses the separate room transport hold and spends no map-authored allowance. Ordinary games retain their existing menu pause behavior. The singleplayer native command semantics are tested, but the solo Android menu deliberately retains its existing local pause path; this is not a claim of a new solo shared-pause interface. No physical-device test is claimed.

## Verification

`tests/run_eud_pause104.py` binds production sources, native binary, fixture generator, fixture archives, caller-owned MPQs, optional retail executable and optional original Bounce archive by SHA-256. It checks source/input stability during execution. The final release report must be generated against the integrated test104 engine with both palette and pause support. Earlier isolated tests against final103 plus this feature are diagnostic evidence only.

The tests exercise:

- Exhaustive unsigned-byte allowance transitions, masked access and bounded address recognition without assets.
- Real native memory dispatch, map-authored budgets, malformed packet rejection, first-trigger preservation, occupied/inactive owner rules and unchanged ordinary-game behavior.
- Actual ordered moving-unit freeze/resume, continued transport, snapshot restore/migration and rejection without mutating the live world.
- Two timing profiles and two local viewpoints,400 saved continuation frames and480 exact replay frames.
- Production `RoomMatch` with delayed in-process peer links and a deterministic mock engine: command delivery, exhausted allowance, remote Resume while a menu stays open, background separation, paused save/fresh reload and a departed pausing peer. Native semantics are exercised separately, rather than claiming this Java mock is the native engine.
- The retained ordinary two-through-eight-player room regression.

Example invocation, from the project root:

```sh
python3 tests/run_eud_pause104.py \
  --data /path/to/caller-owned/1.16.1/data \
  --java-home /path/to/jdk17 \
  --json-jar /path/to/json-20240303.jar \
  --retail-exe /path/to/StarCraft.exe \
  --original-map '/path/to/EUD Bounce Ball II 0.8.scx' \
  --compile-lock /path/to/shared-compile.lock
```

The final integrated ENGINE104 run passed2,891 native checks,22,547 asset-free checks,250 menu-transition checks,5,342 delayed-room pause checks and84,909 retained ordinary room checks. Source, original-input and generated-fixture hashes stayed unchanged throughout the run. Native replay covered480 frames and save continuation400 frames. See `validation/eud-pause104.json` and its bound logs in `build-native/eud-pause104/`.

The two new CC0 fixtures are `eud104-pause-inert.scx` and `eud104-pause-authored.scx`, generated reproducibly by `tests/create_eud_pause104.py`. They may be added to the separate test map pack. Their manifest and exact generator hash are in the validation report.

## Original Bounce boundary

The unchanged original `yzq5jHGx-EUD Bounce Ball II 0.8.scx` crosses the previous pause-table fault in both Modern and Classic profiles. It then stops at frame2 on write `0x006C9884`, trigger `0x1096CB40`, player8. The probe reports that the allowance table was actually written before this new boundary. This is progress through a startup blocker, not a successful playthrough.

The next address is in the 209-entry Flingy movement-control byte table at `0x006C9858`, entries44–47 for this dword. This is established by pinned [eudplib flingy.py](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/scdata/flingy.py). Retail instruction `0x004963A0` reads the same table and copies the byte to the unit's movement field at offset`0x27`; `0x0045431E` also reads it for an existing-unit decision. The existing engine already maps this table and serializes its live DAT values; it rejects movement-control values above2 at write time. This boundary is therefore a rejected value in a mapped table, not a missing table. The diagnostic probe prints the unchanged dword and candidate action values so a later pass can investigate encoded startup writes and the actual consumer behavior. This pause patch does not relax that guard. In both profiles the failing dword was `0x02020100`; action30 subtracts `0x00000200`, producing `0x0201FF00` and moving entry45 from1 to255 through a borrow. The staged whole-dword write is rejected before committing any field. The same trigger has a later subtraction at action41, but that action has not executed at the failure. Whether subsequent authored operations restore a valid movement mode remains unverified.

## Integration files

- `patches/native-eud-pause104.patch`: prepared native-engine changes only, against immutable final103 engine baseline.
- `patches/native-source-pause104.patch`: direct native and Java changes against final103 source. It contains the pause schema17 draft for coordinated merge and no app/build version edits.
- `native/generated/wasm_main.cpp` is a generated copy for isolated tests. Integration regenerates it from the patched engine and must not distribute it as a separate engine patch.
