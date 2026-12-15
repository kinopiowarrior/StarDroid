# Live EUD UMS presentation in test112

Solo EUD Center View now uses the same deterministic gradual scroll and shared
Wait contract as ordinary UMS. Its binding retains the exact live node address,
owner list and action cursor. Moving nodes into STR payloads is supported.
Unlinking or disabling a node, changing its action, cursor or destination, or
resuming it under another Current Player cancels its old callback and releases
only the indefinite Wait it claimed. A later unrelated Wait is preserved.
If a preceding node replaces the action and changes Current Player in the same
pass, cleanup preserves the replacement action's live pending flag.

Escape during an eligible paused solo EUD cinematic now follows the live node
list, applies the authored running/skip-lock flags, records command 216, and
allows gameplay actions to finish while suppressing skipped presentation.
Availability queries do not initialize the VM or edit trigger flags. Cyclic,
unaligned or unreadable live lists are rejected before any skip flag changes.
The retail built-in expansion-campaign restriction is retained.

Camera origins continue to use the existing canonical camera state and
current/previous memory transactions, including unaligned unsigned16 origins
outside the map; only the displayed viewport is clamped. Multiplayer Center View remains immediate;
paused and computer-owned Center View remain no-ops. No Windows code executes.
The verified curve advances in deterministic 10 ms substeps inside 42 ms simulation
frames. Device wall-clock scheduling and inherited manual-scroll acceleration
remain intentionally outside this deterministic implementation.

Schema 21 adds the live node binding to the existing scroll state. Validation
checks node membership, live action/cursor/flags, the destination, owner, and
shared Wait before publishing a loaded world. Older saves default to an idle
EUD binding. Replays retain camera input and cinematic skip commands, independent
of render cadence and viewport size. Binding state participates in the native
synchronization hash.

Run `python3 tests/run_ums_presentation112.py --data ../game-data1161` for the
original CC0 scenarios. The suite retains ordinary 111 Center View and cinematic
checks and adds EUD scroll save/replay, malformed-save rejection, live mutation
and Current Player cancellation, STR relocation, live skip locks, and cyclic
or unreadable list rejection. It also checks independent current/previous camera
origins and committed camera writes during an active EUD scroll. `tests/inspect_ums_presentation_reference112.py --exe PATH`
rechecks the exact caller-supplied classic executable statically; it never runs
or redistributes the executable. The existing EUD camera 105 regression suite
continues to verify the current/previous memory ABI and multiplayer behavior.

These authored scenarios are not full community-map playthroughs or a physical
Android-device test. Historical 111 reports and tests are unchanged.
