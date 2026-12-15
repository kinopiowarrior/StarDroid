# Test102: bounded camera and resource HUD presentation

This pass adds two shared adapters found in unchanged community maps: the
49-byte mouse/keyboard scrolling table used by RandomHeroModern, and the
resource-dialog origin used by Bounce Ball. They affect actual Android camera
movement and HUD drawing. They are not map-name exceptions or inert memory.

## Supported memory and consumers

| Classic address | Supported view | Actual consumer |
| --- | --- | --- |
| `0x513B68` through `0x513B98` | 49 raw bytes, seven levels × seven acceleration steps | Android keyboard arrows, mouse edges, placement/selection touch edges, and continuous controller camera movement |
| `0x513B99` through `0x513B9B` | Original three zero bytes in the final aligned DWORD; transient destructive reads must restore them | End-of-pass/save validation rejects authored changes to these neighbors |
| `0x68C234` | Read-only resource dialog identity, represented by bounded virtual root `0x77000000`; existing destructive-reader shadow applies | Access to the already-loaded `rez\\statres.bin` root |
| Virtual root + `4` | Packed signed 16-bit left/top coordinates | `NativeHud.drawResources`, using the delta from the immutable imported root |

Other dialog fields, children, links, callbacks and pointer arithmetic outside
that one origin word remain explicitly unsupported. Virtual addresses never
expose host pointers. A resource dialog is not a general Windows GUI emulator.

## Evidence and limits

`tests/inspect_eud_presentation102.py` statically checks the caller-owned
1.16.1 executable with SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
The executable is neither executed nor redistributed. The checks establish:

- Exact 49 table bytes and the three adjacent file-backed zero bytes.
- Seven-byte row stride, acceleration counter capped at six, individual byte
  selection and calls to camera movement.
- `rez\\statres.bin` initialization, the stored/cleared dialog pointer, and
  signed 16-bit left/top drawing reads at offsets four/six.

Pinned primary references supplement those checks:

- [EUD Book: mouse and keyboard scrolling](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/MouseandKeyboardScrollSpeed.md)
- [BWAPI dialog layout](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWAPI/Source/BW/Dialog.h)
- [EUDEditor BIN editing](https://github.com/Buizz/EUDEditor/blob/8582ec5f240d1482f69ef3f8fadd400e6fe2de86/EUD%20Editor/Module/BinEditModule.vb)

The Android camera adapter deliberately uses a portable time-based ramp:
42 ms per step, starting at step one, capped at step six. It integrates across
step boundaries and caps resumed frame time at 50 ms. Existing Android speed
settings map monotonically to the seven rows. Speeds remain proportional to
the selected raw byte, normalized to the original final step for that row.
This is not a claim that Android reproduces the retail executable's input
polling cadence or its separate stored mouse/keyboard setting values.

Unmodified tables retain the existing camera path. Zeroing the whole table
stops the four continuous camera paths. Direct drag, minimap clicks, portrait
centering and trigger Center View remain separate operations. The local ramp
resets on idle/reversal, focus and modal changes. SDL/browser input consumers
are outside this Android adapter's tested scope.

## Resource layout

The original imported BIN root is captured during EUD initialization, before
authored triggers or archive-priority changes. It describes the resource
dialog already loaded for the session, not a subsequent implicit resource
open. Save compatibility signatures include this immutable baseline; restore
candidates copy it from the live session.

With the inspected original data, the root is `(220,0)`, while the first
resource icon is at root-relative x216. A map writing root `(0,64)` therefore
moves the existing bar by `(-220,+64)`. The production renderer scales that
delta with the resource UI scale and retains its adaptive right anchor for
widescreen layouts. An absent/restored overlay produces identical ordinary
HUD pixels. Signed coordinates and deliberate offscreen positions are honored.
The resource bar has no interactive hit targets to move.

## Persistence and tests

Schema15 adds at most14 sparse aligned presentation words: 13 scroll DWORDs
and one packed resource origin. Defaults are canonicalized away. The map's
authored words are saved and hashed; local camera position, input-ramp phase
and HUD draw transforms are not added to synchronized state. Existing ordered
EUD camera input collection is retained. Schema14 and earlier clear the new
overlay. Invalid addresses, final-word neighbor changes, redundant defaults,
or an overlay outside initialized EUD state reject save/restore atomically.

The dedicated gates are:

- `run_eud_presentation102.py`: actual native memory/JNI queries; all49×256
  raw values, masked writes and neighbors; virtual pointer reader; imported
  signed origins; canonical hashes; malformed save/restore; schema14 migration;
  immutable loaded baseline; Classic/Modern solo/network saves and replay.
- `run_desktop_input102.py`: actual extracted production input methods with
  all retained desktop95 assertions, four continuous camera consumers, seven
  rows, all256 raw speeds, frame-rate independence and lifecycle bounds.
- `run_gamepad102.py`: retained gamepad81 assertions with current setup fields,
  plus pixel comparisons of actual `drawResources` using imported icons/fonts
  at widths640/960 and scales100/125/150 percent. The old group-size test input
  is bound to today's independent group-size setting; expected assertions are
  retained. AWT/JNI shims do not emulate a physical Android device.
- `inspect_eud_presentation102.py`: static reference evidence above.

Two original CC0 positive scenes are suitable for the separate map ZIP:
`eud102-presentation-scroll.scx` and `eud102-presentation-hud.scx`.
The generator also creates an inert harness scene and deliberate rejection
scenes; those are excluded from the positive map pack. A passing bounded scene
or unchanged map prefix is not a complete community-map playthrough.
