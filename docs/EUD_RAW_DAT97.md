# Raw DAT bootstrap values and tech column layout

Compiled maps sometimes store temporary encoded values in native DAT fields and restore them before the engine consumes them. Test97 preserves all 256 possible unit sight bytes, both 44-byte technology flag columns, and every 32-bit image iscript ID. Reads, masked writes, synchronization, and snapshots preserve the exact bits. This does not make arbitrary sight radii or missing scripts executable: `reveal_sight_at` rejects a range outside 0–11 before reading terrain or modifying visibility, and `iscript_set_script` rejects a missing ID before changing the selected script.

The `techdata.dat` loader also needed correction. Its last 88 bytes are two separate 44-byte columns, not 44 interleaved 16-bit entries. The corrected loader places byte `0x2EC + id` in the low byte of the native `flags` field and byte `0x318 + id` in its high byte. EUD memory continues exposing them as separate byte arrays at `0x00656350` and `0x006564B4`. It preserves all bits rather than normalizing either byte to a boolean.

This layout is independently listed in the [EUD Book offset table](https://armoha.github.io/eud-book/) and verified directly against the caller-provided 1.16.1 executable, SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. At `0x004CCCA3` it selects the tech descriptor table `0x005137D8`. Its last descriptors at `0x00513844` and `0x00513850` each specify one-byte entries and a count of 44. The loader at `0x004D2EC0` multiplies entry width by count, copies that column, then advances the source pointer by exactly that amount at `0x004D2EEC`. The executable was read statically and never run.

Reproduce the static evidence from the supplied executable without executing or redistributing it:

```sh
python3 tests/inspect_techdata97.py --exe STARCRAFT_1161_EXE --output validation/techdata-reference97.json
```

New games use the corrected layout. Schemas through 9 retain their historical EUD-visible default bytes through the canonical `legacy_tech_flags97` marker; restoration reconstructs the old interleaved default before applying saved sparse DAT overlays. The marker remains set when such a game is saved again as schema10. Immutable imported assets are unchanged.

`tests/native_eud_rawdat97.cpp` checks all imported technology flag bytes, synthetic columns whose values distinguish adjacent IDs, packed/nibble masks, every sight-byte entry, signed/high-bit iscript patterns, temporary restoration, save/hash roundtrips while values are encoded, and native-use rejection before mutation. It also checks that restored supported values resume native sight/script behavior and that a new map starts with clean imported data. The test97 copies of retained memory95 and sprites96 suites now check deferred native-use validation; the baseline test96 project remains unchanged.

```sh
python3 tests/run_eud_rawdat97.py --data CORE --map EUD_MAP --out OUTPUT
```

The development run with the caller-owned archives and original Potatos fixture passed **1,190 checks** after a fresh native compile, with source hashes unchanged throughout. The exact source/input/binary hashes are retained in `validation/eud-rawdat97.json`. This is a focused host test, not a complete map playthrough or an Android-device result.

The separate `unknown` field before the icon column is still the existing combined native field; no new raw-memory or executable behavior for those two restriction arrays is claimed here.
