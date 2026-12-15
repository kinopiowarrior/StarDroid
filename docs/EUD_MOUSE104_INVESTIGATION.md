# Random Hero mouse-state boundary

The test104 palette change exposes a subsequent Random Hero Modern dependency: its trigger at `0x1982E3E4`, frame 2, reads `0x006CDDC0`. The first condition is a masked Deaths comparison: exactly `8`, mask `8`. This detects the right mouse button's captured state; the following condition checks a map variable before handling the input. The unchanged original map is not yet playable past this boundary.

## Retail meaning

The supplied 1.16.1 executable's mouse-message dispatch table at `0x004D2684` resolves these cases:

| Message | Handler | State effect |
| --- | --- | --- |
| `0x0200` mouse motion | `0x004D24DC` | Sets pending-motion bit `0x01`; stores bounded click coordinates |
| `0x0201`, `0x0202`, `0x0203` left down/up/double click | `0x004D234C`, `0x004D236F`, `0x004D2392` | Sets/clears/sets captured bit `0x02` |
| `0x0204`, `0x0205`, `0x0206` right down/up/double click | `0x004D241E`, `0x004D2441`, `0x004D2464` | Sets/clears/sets captured bit `0x08` |
| `0x0207`, `0x0208`, `0x0209` middle down/up/double click | `0x004D23B5`, `0x004D23D8`, `0x004D23FB` | Sets/clears/sets captured bit `0x20` |
| `0x0215` capture changed | `0x004D2539` | Calls `0x004D1D40`, which clears held mask `0x2A` |

The down and double-click helpers (`0x004D19C0`, `0x004D1A50`) reject the event if another button's `0x2A` bit is held. The up helper (`0x004D1940`) also tests the remaining captured-button mask before writing. Thus the field reflects the engine's admitted/captured mouse state, not merely three independent hardware booleans.

The motion bit has a different lifetime. The input pump at `0x004D1C90` tests bit 0 and calls `0x004D1AE0`; that routine clears it before dispatching the pending motion. It is not a keyboard tap held for a simulation-frame count. The adjacent coordinate DWORDs `0x006CDDC4` and `0x006CDDC8` are identified as mouse click positions by pinned Teippi `src/offsets.h`, and the retail handlers independently confirm their writes. The investigation does not establish a complete lifecycle for reserved bits or arbitrary persistent map writes.

## Existing project input cannot reconstruct it exactly

Shared command 206 transports a virtual-key byte and down/up state, 207 transports the logical camera, 208 transports a keyboard pulse lasting 32 simulation frames, and 209 releases synchronized keyboard/chat input. Their validated replay and save state contains keyboard rows, key-pulse deadlines, and camera positions. No existing shared command transports mouse motion, mouse coordinates, capture changes, or the accepted mouse-button sequence.

Actual mouse events enter `native/generated/wasm_backend.cpp` and maintain local `button_state` and cursor coordinates. They are then used by the local interface to issue game commands. They do not update the shared virtual-key rows. The Android keyboard collector maps physical keyboard keys, while mouse handling follows its separate pointer path. Mapping virtual-key slots 1/2/4 to captured flags would consequently miss real pointer input, misrepresent simultaneous buttons, and omit pending-motion behavior. Reading the local backend directly would also break viewpoint independence and replay determinism.

A correct implementation needs a defined ordered pointer-input record, bounded canonical state per input owner, capture/release behavior, frame/input-pump semantics, and corresponding replay/save validation. It can reuse the existing input architecture, but it is larger than a memory-address projection. There is no complete, bounded derivation from the current synchronized commands, so test104 leaves the read unsupported. No constant-zero field, opaque storage, or map-specific exception was added.

`validation/mouse104-feasibility.json` binds this inspection to the original map, retail executable, inspected project sources, and the failing-state dump hashes. No retail executable or decoded map bytes are redistributed.
