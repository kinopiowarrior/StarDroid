# Bounded common memory and client controls in build105

This work closes concrete gaps inside the existing portable classic-client
model. It does not extend the target to arbitrary machine code, DLLs, unrestricted
allocation memory, new-client graphics layouts, or arbitrary native UI callbacks.

| Area | Implemented behavior | Boundary |
| --- | --- | --- |
| Live CUnit `+0x14C` | Writes the actual repulsion flags, direction and stored cell; subsequent pressure movement and grid decrement consume those values. | Stored X/Y must address the active native grid. A raw write does not redistribute grid counts. |
| Allocated CUnit `+0x8C` | Retains the real reserved WORD through live and death-animation states while preserving rank/kills; includes save, live/dead sync hash and reset on allocation. | Free-slot guards remain. This is bounded map data, with no invented gameplay effect. |
| CUnit build queue `+0x98..+0xA0` | Validates and updates the five-entry native queue, preserving adjacent energy and actual Train/TrainFighter behavior. Raw stores do not refund resources or destroy hidden build units. | Contiguous entries ending in ID228; circular holes, limbo queues and morph/build reservations remain unsupported. |
| Player force/name | Force0..4 updates live condition/action groups;24 name bytes plus NUL feed chat, leaderboard and results labels. | IDs/controller/race stay native lifecycle fields. Existing per-player trigger lists and initial room/replay identities remain separate. |
| Chat modes 3/4 | Ordered Allies and selected-player recipient modes; sender alliance row controls mode3; mode4 uses the synchronized mask. | Native text buffers are filtered. Direct retail recipient-filter memory at `0x57F1DA` is not exposed. |
| Authored replay buttons | Selected-unit replay callbacks and submenus reach the normal HUD and exact native command bridge; Android offers a Map controls toggle. | Playback-local callbacks only; ordinary gameplay buttons stay unavailable during playback. |

The live unit words came from unchanged community-map execution: Bounce Ball
cleared repulsion words on units created during startup; Random Hero Modern
reached a low-WORD write at `0x610924` (CUnit1411 `+0x8C`), then the same field on an allocated dying record. Bounce subsequently edited player7 force/name bytes. God Tower4/5 exposed queue clearing after both main creation buttons were actually invoked. These are evidence for
individual field support, not proof that either entire map can be played through.
The original-map corpus receipts record how far the integrated build advances.

A replay row without a hotkey now exports an empty tab-separated field. Previously
its zero byte truncated the JNI string, hiding later authored rows. Replay and
unbound live rows dispatch the existing card index and token; native code checks
the current row before execution. Spectator replay inspection does not index a
negative player's resource array. The standard playback panel remains available.

Chat's All → Allies → occupied player cycle uses the current human roster and
includes the sender in a selected-player mask for local echo. Changing or
submitting this EUD editor uses the ordered native stream, including multiplayer
and replay. The Java RoomMatch broadcast log is bypassed for EUD submissions so
it cannot display filtered messages to unintended recipients. Ordinary game and
lobby chat retain their existing route. This is presentation/trigger recipient
compatibility, not encrypted or confidential transport.

Schema18 serializes the eight recipient masks (default255 for older saves) and
the allocated reserved WORD (default0). Live/dead reserved words are hashed; free copies remain excluded and reset on allocation. Names, forces and queues already have save storage. Existing repulsion fields already participate
in saves and sync. Action214 is `(mode,mask)` after its opcode; host command45
queues it, and query57 supplies the current human roster and local slot. Replays
use engine105 and validate both scenario mode and recipient-action shape.

Primary references are the user's pinned 1.16.1 executable and
[teippi's Unit declaration](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.h).
The static inspector checks27 exact executable witnesses and four pinned source
hashes. Retail mode3 builds its mask from the sender's alliance row, mode2 temporarily
selects all recipients, and mode4 retains the selected filter. Initialization at
`0x4A036B` zeros `+0x8C..+0x8F`; teippi identifies the first WORD as `unused8c`.
Repulsion's native consumer reads stored X/Y at `0x453452..0x45346C`. The Force dispatcher at `0x45FC0D` reads the live team byte before invoking condition/action callbacks. Teippi's `ProgressTriggers` walks existing per-player trigger lists; this implementation does not rebuild those lists or reapply initial alliances on a force write. Its `Order_Train` consumes the current queue entry, switching to Nothing for ID228, while state2 continues the already allocated build unit. No executable,
retail assets, or reference implementation source is redistributed.

Verification entry points:

- `tests/run_eud_memory105.py`: real native original fixtures, exhaustive reserved
  WORDs, repulsion cell/flags/direction edits and movement/decrement consumers,
  real training consumers, force action/condition groups, original replay-name separation,
  chat masks/modes/scenario rejection, save continuation and replay viewpoints,
  authored replay callbacks through the actual host command bridge.
- `tests/run_chat_recipients_ui105.py`: actual extracted Java editor methods and
  the production recipient model,8724 checks with native/IME doubles.
- `tests/run_replay_controls_ui105.py`: actual extracted Java replay methods,
  76 checks including toggle, unbound rows, exact tokens, hotkeys and three widths.
- `tests/run_replay_controls_ui100.py`:64 retained ordinary playback-panel checks.
- `tests/run_player_names_ui105.py`:660 production decoder/leaderboard/results checks.
  Changed labels cross JNI as ASCII hex; UTF-8 and the selected archive charset
  perform decoding. The tests do not claim installed Korean fonts or automatic
  map-specific legacy charset detection.
- `tests/inspect_memory_reference105.py`: static-only primary-reference witnesses.

Java harnesses do not claim a physical Android session. Community-map playthroughs
and unsupported-address discovery remain separate corpus checks; successful
field regressions do not turn unrelated map failures into passes.

The follow-up `native-eud-fighter-queue105.patch` guards the TrainFighter
completion queue erase, matching the existing Train guard. A cleared raw slot
cannot erase an empty vector; an already allocated Interceptor or Scarab still
finishes into its real parent's hangar. The two original authored fixtures in
`create_eud_fighter_queue105.py` use the ordinary ordered TrainFighter command,
wait for native state2, and clear the queue while retaining the hidden build.
`run_eud_fighter_queue105.py` passed2973 checks,656 saved continuation frames and
1600 replay frames across both timing profiles, verifying costs, supply,
completion, parent ownership and a single hangar fighter.

`verify_native_prepare105.py` reconstructs the complete pinned archive and
ordered patch stack in a temporary directory, without modifying the project.
Its receipt binds the exact preparation scripts, archive, manifests and patch
inputs and compares every generated source file. Run it again on the integrated
project to bind its final stack rather than reuse an isolated-branch receipt.

`native-eud-queue-reservation105.patch` completes the construction boundary:
DroneStartBuild is excluded along with DroneLand/DroneBuild because it immediately
schedules those consumers, which require a reservation. Terran PlaceBuilding and
ConstructingBuilding are also kept outside this training-queue projection.
PlaceBuilding already handles an empty queue by stopping; ConstructingBuilding
uses its actual target building rather than a training entry. Neither behavior
is presented here as general support for editing construction reservations.
The negative regression preserves a Drone's reservation through the actual
StartBuild → Land transition and preserves an SCV's placement reservation.

The later classic CImage frameset/current-frame projection and source-backed height-zero GRP header behavior are documented separately in [EUD_IMAGES105.md](EUD_IMAGES105.md). They use existing image save fields and add the exposed values to the live-image synchronization hash.

Independent current rendering origins and their deterministic owner-pass commit are described in [EUD_CAMERA105.md](EUD_CAMERA105.md); completed saves retain the existing canonical camera fields.
