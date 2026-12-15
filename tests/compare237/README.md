# Build 237 comparisons

Run the host commands in BUILD-1.9.56.txt. The PC path requires an unmodified supported 1.16.1 executable and the user's game archives. Without the executable, the recorded decision tests still run. The script uses the reader and test world from tests/compare236. Each scenario starts in a clean child process.

expected.txt lists 2,029 decisions that agreed across all 16 PC profiles. The first field identifies the numbered matchup, an R-labelled supplemental example, or a dash for a control or other stable trial. The remaining fields are caster, probe spell, subject, mode, distance, second-target flag, expected order and expected target. The probe confirms availability, and each caster can still choose a different researched spell. An unchanged Guard order corresponds to a PC return without an order.

| Mode | Scenario |
|---|---|
| 20 and 21 | An idle hallucination and the real unit with the same energy |
| 29 and 28 | An attacking hallucination and the real attacker |
| 70 and 71 | The subject attacks a Marine with 60 HP remaining on the subject. The subject belongs to an ally or to the caster's owner |
| 82 and 83 | Four enemies with no energy and 50 or 49 shields each, 64 pixels apart |

Target 1 is the first enemy and target 3 is the protected ally. Native tests check both the order and the aim point. The PC test observes 0x4A13C0 through the order calls. For EMP it then supplies the submitted unit order to 0x492140 to check the later validity condition separately. Cases with a weak center verify the native cancellation and unchanged energy. Inputs with a nonzero PC order vary the scoring state, seed, AI campaign flag and dispatcher argument in the same way as the controls.

The source keeps the pre-237 behavior available for saved worlds and replays. The legacy test executes the previous choices on every numbered and R-labelled scenario. Temporary test tables stay in the requested work directory.
