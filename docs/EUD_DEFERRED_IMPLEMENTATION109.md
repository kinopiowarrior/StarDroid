# EUD work retained after test109

The target is broad, useful compatibility through bounded shared engine
behavior. Original maps stay unchanged. A startup pass is separate from an
authored control, a saved continuation, an exact replay and a complete win.

## Explicitly skipped

Keys Movement and Bounce Ball were not pursued in this cycle. Their previous
evidence and acceptance requirements remain in
[the Keys specification](EUD_KEYS_DEFERRED107.md) and
[the Bounce investigation](EUD_BOUNCE107.md). Their unresolved state does not
mean that further investigation is impossible; it reflects the user's chosen
scope for test109.

## Bounded additions are not whole-client emulation

The 64-bit wireframe option models the identified eudplib resource contract.
It does not supply arbitrary 64-bit pointers, native UI controls, callbacks or
all Remastered memory layouts. Additional layouts need a demonstrated byte
contract, owned resources and actual consumer tests.

Read-only image GRP bytes are derived from the real imported assets. Image
pointer-table edits may select another known owned GRP; they do not admit
arbitrary memory as image data. The
classic loader relocates declared frame pointers only. A nonempty undeclared
frame still needs a demonstrated resident pointer target, ownership and
lifetime rules; treating a file-offset-looking word as a valid pointer would
invent behavior. The test108 boundary remains in
[the graphics evidence](EUD_GRAPHICS108.md).

The error-continuation option cannot execute missing native code or repair
arbitrary broken state. It skips only documented operations before unsafe
effects. Structural failures, budgets, partial native actions and invalid
persistent state remain fatal. Recovery outcomes are reported separately.

Manual hotkey support covers the ten numbered groups for each of eight players.
The extra eight retail selection-history groups are outside this implementation.
New authored bindings must resolve a current live classic unit ID; arbitrary
stale-ID injection and classic generation-wrap resurrection are not modeled.
Sparse slots are retained in the native saved group, and recall uses only the
prefix before the first zero. No broader unit allocator emulation is implied.

## Larger deferred features

| Feature | Evidence and scope needed |
| --- | --- |
| Windows machine code and DLL execution | A separate instruction, ABI and system-call environment, justified by representative maps. Team Micro's injected instructions belong here. |
| Arbitrary custom dialogs/native callbacks | A bounded control API with input dispatch, lifetime, save and replay semantics. |
| Independent per-client EUD execution | A clear local/synchronized state split and independently controlled viewpoints. |
| Arbitrary graphics pointers or allocator edits | Real pointer targets, object ownership/free-list lifetime and verified rendering/cleanup after restore. |
| Automatic terrain path rebuilding | A demonstrated original-client behavior or an explicitly separate feature; raw terrain writes alone do not rebuild the path-region graph. |
| Optional map repair | Separate repaired-map identity, changes and acceptance from original-map compatibility. |

Further unit fields, commands and animation combinations remain reasonable
when an original map demonstrates a useful bounded consumer. Complete wins,
physical Android controls and multi-phone radio tests remain open. Detailed
per-map limits belong to the current map assessment and are not overridden by
a successful subsystem test.
