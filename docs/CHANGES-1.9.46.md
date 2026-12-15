# StarDroid 1.9.46 · private normal build 227

These changes build on [1.9.45](CHANGES-1.9.45.md). Assigned computer units recheck a cast both when approaching and when the firing animation releases it. The AI retains its chosen unit when aiming these area effects. Human ground casts keep their usual behavior.

| Case | Corrected behavior |
|---|---|
| 425 | Lockdown checks for an already disabled target. |
| 426 | Parasite checks for an existing mark from any player. |
| 427 | EMP on a unit requires 100 shields or 100 energy on a real spellcaster. An unanchored ground order remains valid. |
| 428 | Irradiate avoids a second application while the timer is active. |
| 429 | Plague checks for an affected or vanished target. |
| 430 | Ensnare skips affected units and still permits a ground cast. |
| 431 | Stasis Field checks for a disabled or vanished target. |
| 432 | A regular cast that loses its valid target during approach gives the PC invalid-target response. Checks include Yamato, Lockdown, Broodlings, Parasite, Irradiate, Consume, Restoration and Optical Flare. |
| 433 | Defensive Matrix uses its own message when the unit disappears. |
| 434 | Hallucination uses its own message when the unit disappears. |
| 435 | Defensive Matrix, Hallucination and Mind Control give the structure warning if the target has become a building. |
| 436 | Invincibility and Stasis are checked in the PC order during specialized spell approaches, including Feedback. Mind Control and Feedback retain their early silent exits. |
| 437 | Late rejection plays the local caster’s error response. Other players, observers and replay viewers remain quiet. |

## Verification

A controlled comparison at PC routine 0x492140 covered 16 orders with 228 target IDs, 16 target states and a ground control for each human and assigned AI caster. The previous build differed on 5,175 of 116,768 rows. The revised build agreed on every row. The cases include artificial combinations to isolate checks.

A separate run compared 145 movement and targeting paths through PC routines 0x492850 and 0x4926D0. All 116 rejections and 29 accepted orders matched. The audio check observes the native mixer channel. English text for several invalid targets is identical. The fixture checks the message against the expected table entry. This procedure tests isolated code paths. It does not simulate an entire PC match.

Run `bash tests/cast227/reproduce.sh /path/to/core /path/to/StarCraft.exe` from the prepared source root. The test requires the supplied 1.16.1 executable, Python Unicorn, the three classic archives and the toolchain described in [the previous harness](../tests/compare226/README.md). Schema 42 preserves earlier save and replay rules. Use matching builds in multiplayer.
