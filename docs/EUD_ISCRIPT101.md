# Retained animation verification in test101

Test101 retains the native animation behavior documented in EUD_ISCRIPT100.md.
The current-source suite is `tests/run_eud_iscript101.py`, which compiles
`tests/native_eud_iscript101.cpp`. It keeps the original test100 scene bytes,
all effect tests, saved continuation, malformed-state rejection, synchronization,
copy, reuse, raw/compiled comparisons and three-viewpoint replay checks.

Schema14 appends chat state after the independent flingy record. The malformed
snapshot tests now encode the actual slot and suffix using the current codec,
verify those bytes at the calculated offset, and then mutate the intended slot
fields. They do not assume the slot is the final world field.

`tests/inspect_iscript_reference101.py` reruns all 48 retained instruction
witnesses against the pinned caller-supplied 1.16.1 executable as static bytes.
It records build101 and the hashes of the current wrapper and retained
inspectors. It never executes the original program. Final measured evidence is
in `validation/eud-iscript101.json` and `validation/iscript-reference101.json`.

The 69 recognized opcode handlers are an inventory, not complete EUD support or
proof that every authored animation combination works. Recursive creation from
the standalone object's Init, immediate main-image destruction by `end` during
the transition into Death, and raw access to the standalone pool's process
pointers remain outside the implemented boundary. Delayed Death ending in the
ordinary animation update remains covered. Arbitrary x86 callback emulation and
physical Android testing are not claimed by this suite.
