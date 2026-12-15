# Build 94 passive extended-owner compatibility

Two previously rejected community maps now load and simulate: `3zsxYgH3` (Random Zone Control) and `zhDrgBd7` (New Guardians 4.0). Their original archives remain unchanged. This is a bounded compatibility fallback, not an implementation of arbitrary extended players or the original game's memory-overflow side effects.

The original executable has twelve player records. A placed unit with an owner byte above 11 can read and write unrelated original-game memory. The [original mapper research and BWAPI-author discussion](https://staredit.net/topic/14361/) documents this behavior; there is no reliable universal “owner modulo twelve” rule. Consequently, active or dying extended-owner units still receive an explicit error instead of indexing outside the simulation's player tables.

The supported passive subset is:

| Authored object | Admission |
| --- | --- |
| UNIT power-ups and flags, types 215–227 | Invincible, non-hallucinated, no zero-HP override |
| UNIT Science Facility or empty Bunker, types 116 and 125 | Same passive constraints |
| THG2 Science Facility or empty Bunker | Authored disabled state |
| THG2 pure graphical sprites | Valid sprite and position; never becomes a simulation unit |
| Start location above Player 8 | Ignored; never used as an array index |
| THG2 installation door | Its owner is Neutral, including when the unused authored owner byte is unusual |

Supported objects use neutral simulation and palette values. The original byte is retained as `unit_t::map_owner` (12–255), while the ordinary `owner` and sprite owner stay within 0–11. This marker is not interpreted as an extra player. Standard Command, Bring, location matching, Kill, Remove, Give and unit-property actions exclude those objects, including queries for Neutral and All Players. Combat deaths also stay out of Neutral death/loss counters, while the actual attacker keeps its kill and destruction credit. An actual ownership transfer clears the marker and makes the object participate normally. Carrying a power-up is not described as an ownership transfer.

The map details show a warning explaining the neutral colors and lack of emulated memory effects. Custom unit names and original map data remain intact. This fallback can differ from the original executable's accidental colors and memory side effects; it does not promise exact retail behavior for those effects.

Save schema 7 stores the raw marker; schemas 1–6 initialize it to zero. Copies, save continuation, native replay and multiplayer checksums preserve it. UMS slot 9–12 SIDE bytes that are not a normal race are normalized to “none” before indexing live race data or recording the replay header; the original CHK remains unchanged. This fixes Random Zone Control's SIDE value 10 without creating an extra playable race or slot. Replay commands remain limited to normal players.

`G4Dqc2dr` (EUD Relay Kerrigan 5.9) contains EUD triggers and 24 Command Centers with extended owners. It remains unsupported while EUD compatibility is deferred. Live initialization now checks EUD admission before creating map units, so its error identifies the actual EUD requirement rather than stopping on the first owner byte.

Validation is recorded in [owners94.json](../validation/owners94.json). The runner builds an independent schema-6 save using the untouched build-93 source, imports it in build 94, exercises all 244 extended owner bytes, checks trigger isolation and normal ownership transfer, and verifies per-frame replay on the generated fixture and both original maps. Separate idle-peer runs use a 6,000-frame ceiling with exact save continuation. A natural defeat or bounded idle run is not a winning playthrough. No physical Android result is claimed.

Run with caller-supplied original game data, the unchanged source-93 baseline, and the pinned map corpus:

```sh
python3 tests/run_owners94.py --data /path/to/core-data \
  --baseline93 /path/to/StarDroid-1.1.1-UMS-test93 \
  --java-home /path/to/java17 \
  --corpus-dir /path/to/ums92-maps/maps
```
