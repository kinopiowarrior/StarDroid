# EUD keyboard and camera input (build 95)

EUD maps can read keyboard bytes at virtual address `0x596A18` and camera coordinates at `0x628448` / `0x628470`. These values come from recorded, per-player input snapshots. They never read Android process memory. The interpreter uses the executing trigger owner's snapshot so multiplayer peers and replays receive the same input.

Camera coordinates use a logical 640 × 400 map viewport, with eight-pixel alignment for ordinary camera navigation. A CenterView action updates its owner's logical position immediately, so later triggers in the same pass can read it. The displayed viewport retains the player's zoom and screen width. Clamping or resizing that display does not feed a new camera command back into the scenario. Camera-memory writes preserve their raw coordinate bits; the visible view updates after the owner's trigger pass, whose final coordinates must fit the supported unsigned 16-bit range. A destructive read that subtracts and restores camera bits therefore does not move the display.

## Android controls

An EUD match shows **Map keys**. The first page lists keys detected in active original CHK conditions. For compiled maps, **All keys** provides a paged keyboard including letters, digits, function keys, modifiers, navigation, punctuation and the numeric keypad.

- Tap a key to send a pulse lasting 32 simulation frames, long enough to cross a normal trigger polling interval.
- Hold a button to keep that key pressed. Tap or hold it again to release it.
- **Release all**, opening the ordinary game menu, suspending the app or losing input focus releases held map controls.
- Physical keyboards retain real key-down/key-up lifetimes. Map scripts observe those keys alongside normal game shortcuts.
- Releasing a physical key preserves the same key when it is held by the touch controls. Left and right Shift, Ctrl and Alt keys share their map-visible modifier state.
- Replay viewing cannot emit map input.

The popup uses the original race button artwork and fonts. It remains translucent, contracts to the number of displayed rows, pages larger keyboards, and keeps controls inside the panel. The world button avoids the enlarged control-group and selection/move buttons.

## Native stream

The native framed command stream reserves:

| Opcode | Payload | Meaning |
| --- | --- | --- |
| 206 | key byte, boolean down byte | Physical/held key edge |
| 207 | unsigned 16-bit X and Y | Changed camera origin |
| 208 | key byte | Touch pulse |
| 209 | empty | Release held keys and pending pulses |

Input belongs to the issuing player's slot. Camera snapshots are added before a relevant key event and before collecting/stepping changed local input, including the first simulation frame. Duplicate pending camera records are avoided. Rendering and replay camera movement cannot mutate these snapshots. The input records are excluded from game-order APM.

The action reader validates owners, boolean states, truncated payloads and camera bounds. Normal maps ignore EUD state mutations. Snapshot schema 8 and the shared simulation hash retain held keys, pulse deadlines and cameras; the replay/network validators require the matching native protocol.

Snapshots also retain the local camera collector's presentation baseline. This preserves a pending first capture or an unrecorded pan when resuming the same viewpoint. That baseline is excluded from the simulation hash; another player restoring a network snapshot starts from their own synchronized logical camera.

## Validation

`tests/run_eud_input95.py` exercises:

- Every keyboard byte for all eight players through the production native action reader.
- Exact original controls from the WW2, Zerg maze and Larva maps. Packed-dword decoding identifies W/E/Q/F5/F7/F8, Z and Alt respectively; Larva also reads camera coordinates.
- Masks, disabled/unowned triggers, truncated data and protected-CHK cycles.
- Production Java compilation against Android SDK 35 and physical key mapping with its actual constants.
- Production popup methods, original fonts and race panels at five widths; all keyboard pages, tap/hold/release callbacks, translucency and enlarged control sizes.
- Authored EUD command slots, including worker Patrol/Hold and an explicitly positioned Cancel button.

The focused native test contains 8,206 assertions. `tests/run_desktop_input95.py` also exercises physical and touch-held controls together, both modifier keys, popup transitions, focus cleanup, chat and replay isolation, alongside the retained mouse, controller and menu routing checks. Separate EUD map tests verify the real trigger effects and full save/replay/multiplayer progression. The UI harness is an AWT adapter; physical Android/USB/Bluetooth input testing remains outstanding.

`tests/run_eud_camera95.py` exercises local and remote CenterView, five physical viewport sizes, map edges, resize feedback, ordinary pan input, masked camera-memory writes and temporary destructive reads. The original Larva map's Alt → camera condition → create/kill action chain is checked separately with saves and frame-by-frame replays.
