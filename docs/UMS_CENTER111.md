# Ordinary UMS Center View in test111

Ordinary single-player UMS Center View now moves the camera toward its authored
location and holds the trigger's shared Wait slot until arrival. The next
trigger pass completes the action and releases its camera lock. Two consecutive
Center View actions therefore finish in order before later gameplay actions.
Multiplayer Center View remains immediate. Starting Center View while Pause
Game is active, or for a computer owner, is a no-op.

The existing EUD camera-memory behavior and built-in campaign presentation keep
their earlier paths. This addition applies only to ordinary non-EUD solo UMS.
It does not promise identical animation timing for Windows, phone frame rates,
or maps that manually implement scrolling through EUD memory.

## Reference contract and timing projection

`tests/inspect_ums_center_reference111.py` checks 17 instruction witnesses and the
seven-entry scroll curve in the caller-supplied, pinned classic executable. It
never executes that executable. The receipt binds both the inspector and the
prepared-engine patch to their source hashes.

The retail action reads the low byte of its location operand. Its destination is
the location midpoint minus `(320, 200)`, bounded by map dimensions minus
`(641, 401)` and aligned down to eight pixels. It claims the owner's shared Wait
with timer `-1`, without replacing a Wait already owned by another action.
Arrival clears that Wait and requests the next trigger pass; the resumed action
then releases its scroll lock.

The verified acceleration curve is `0, 8, 24, 32, 40, 56, 64` pixels. Its index
increases toward six and decreases when a step would overshoot either remaining
axis. Retail calls this outside simulation, when its wall-clock interval is
more than ten milliseconds. Test111 projects the curve onto ten-millisecond
substeps within each canonical 42-millisecond simulation frame. Each authored
scroll starts with acceleration zero. Windows can inherit acceleration from
manual scrolling; that device-dependent state is deliberately not modeled.
An unaligned legacy camera converges using one-pixel final steps.

The result is a deterministic gradual scroll with a blocking trigger contract,
not an exact reproduction of Windows scheduling. Rendering cadence and phone
viewport size cannot change when gameplay actions resume. Rendering can show
only the camera position reached by the most recent simulation frame.

## Save, replay and input

Ordinary solo UMS now records manual camera changes through existing command207
so a later Center View begins from the same canonical origin during replay.
The packet shape and existing EUD camera ABI do not change. Resizing the viewport
updates a presentation baseline and does not introduce a gameplay camera move.
Manual panning during an active authored scroll cannot replace its origin.

Schema20 saves retain the target, owner, pending/active flags, curve index and
substep remainder. Active states are checked against a live suspended Center
View action and its indefinite shared Wait before publishing a loaded world.
Canonical camera state also participates in ordinary solo UMS replay hashes.
Old saves did not retain viewport dimensions or ordinary camera packets. Their
stored screen origin is interpreted in the fixed classic viewport, with an idle
scroll state; the loading device's viewport is not used to infer gameplay state.

Cinematic Escape cancels the owned scroll. Retiring its player/trigger list,
changing its owner to an inapplicable controller, or completing an action while
another trigger has paused the game also releases its lock. Cancellation clears
only the indefinite Wait claimed by that scroll; an unrelated later Wait is
preserved.

## Validation

Run:

```sh
python3 tests/run_ums_center111.py --data ../game-data1161
python3 tests/inspect_ums_center_reference111.py \
  --exe '../private/recovered-inputs/StarCraft(1).exe'
```

The original CC0 fixtures cover sequential authored scrolls, a preceding shared
Wait, a different owner's independent Wait, multiplayer immediate behavior,
paused no-op, low-byte location operands, controller exclusions, retirement and
Escape cleanup. The native run checks active save continuation, rejected
checksummed malformed states, recorded replay with another viewport, and
multiple rendering calls between simulation frames. It also checks ordinary
manual camera packets and resize suppression.

Receipts are `validation/ums-center111.json` and
`validation/ums-center-reference111.json`. The native receipt binds the complete
compiled native source graph, executable, fixtures and caller-owned archives.
These authored fixtures are not community-map playthroughs or a physical
Android-device test.

The retained EUD camera suite runs unchanged through
`tests/run_eud_camera111.py --data ../game-data1161`. Its separate
`validation/eud-camera111.json` receipt verifies current/previous origin
transactions, recorded camera input, native pixel movement, saves and replays
under both timing profiles. It is a regression guard for the established EUD
path, not evidence that EUD maps acquire the new ordinary-UMS scroll behavior.
