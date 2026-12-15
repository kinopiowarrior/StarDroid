# Ordered EUD mouse input — test105

The classic captured mouse state at `0x006CDDC0`, X coordinate at `0x006CDDC4`,
and Y coordinate at `0x006CDDC8` now come from recorded input for the executing
trigger owner. Left, right and middle capture use bits `2`, `8` and `32`.
A different button cannot take capture until the current one releases. Repeated
or double presses of the same button retain capture. Capture loss clears held
bits without replacing the last position.

Motion dispatch sets bit `1`. The shared input pump consumes it before trigger
simulation, including during a shared pause; replay uses the same pump ordering.
This is a pending-motion flag, not a keyboard pulse or a persistent moving flag.
Reads and temporary subtract/restore readers use this real state. Arbitrary
persistent writes to the input fields remain explicitly unsupported.

## Controls

Physical mouse motion and button edges enter the existing ordered command stream.
Android duplicate DOWN/BUTTON_PRESS and UP/BUTTON_RELEASE events do not duplicate
edges. Menu/focus/device changes release capture. Replay viewing emits no input.

For touch, open **Map keys → Mouse controls**, choose **Left**, **Right** or **Middle**, then
hold or drag on the battlefield. These are real held input lifetimes. Left/right
also use the existing native selection/order path. UI and HUD controls retain
normal touch behavior. Choose **Normal touch** or **Release all** to exit this
mode. A short tap may miss a map that polls infrequently, just as a short physical
mouse click can; hold the button when the map requires a held input.

World coordinates account for display zoom and the recorded classic camera.
They clamp to the classic 640×480 input plane. A point outside that classic
viewport on a wider/zoomed display cannot represent a larger classic coordinate.
HUD pointer positions are normalized horizontally to the classic screen.

## State and validation

Command `213` carries event byte and unsigned 16-bit X/Y. Decoders reject unknown
events, coordinates outside 640×480, bad owners and malformed lengths. Input is
stored per owner, copied with the world, included in the synchronization hash,
and saved in schema18. Schemas1–17 initialize it empty. Ordinary maps do not
accept pointer mutations; departed or settled players release capture.

`tests/run_eud_mouse105.py` exercises actual trigger-driven resource effects,
exclusive capture, all owners/buttons, readonly staging, invalid input, saved
continuation, exact replay frames, two viewpoints and both timing profiles.
It also compiles every production Java source against Android API35 and runs
production desktop/touch routing plus popup controls at four display widths.
`tests/inspect_eud_mouse105.py` verifies pinned retail capture and pump witnesses.
No game executable, game data archive or original community-map edit is included.

Original Random Hero Defense Modern passes the old mouse-state read and reaches
a subsequent CUnit memory field. This focused change alone does not establish a
complete playthrough. Physical-phone and actual wireless input testing remain
outstanding.
