# StarDroid EUD test build 95

Build 95 adds a portable EUD interpreter, live memory adapters, compiled trigger payloads, custom command buttons, requirement programs, synchronized map keys and classic camera coordinates. It retains the terrain, minimap, portrait, lobby and UMS fixes from build 94. Install over the previous app with the same signing identity; all multiplayer peers must use build 95.

This is bounded EUD compatibility: **4 of 6 original EUD archives passed the requested checks**. The table below separates unsupported authored capabilities from unresolved runtime failures. A successful release-verification receipt does not mean every map passed.

## Implemented behavior

- EUD and EUDX conditions/actions use 32-bit arithmetic and masks. Trigger lists and STR payloads remain writable while running, including live next pointers and self-modified actions.
- Supported addresses connect to real resources, deaths, switches, units, sprites, supply, upgrades, technologies, locations and DAT values. Unknown operations raise an address/trigger/player/frame diagnostic instead of silently doing nothing.
- All seven 209-entry Flingy DAT tables expose bounded sprite IDs, movement control, speed, acceleration, halt distance, turn speed and the original unused field. Edits use an isolated per-map copy shared by native unit/projectile initialization and movement queries. Saves restore that copy and its overlay; loading another map preserves the immutable original data. Existing units retain their cached movement fields until a native speed refresh.
- Older eudplib destructive reads can temporarily subtract and restore readonly values. Persistent writes to unsupported readonly data are rejected; the simulation clock and original archive identity remain intact.
- Compiled maps can read the original archive header and complete decrypted hash/block tables through virtual addresses. No map bytes or archive checks are stripped or rewritten.
- Custom command cards preserve authored positions, icons and shortcuts and route supported callbacks to native commands. Requirement bytecode changes affect the corresponding native build/research/ability checks.
- Current-button-set reads use the executing owner's synchronized selection. Empty, single-unit and unambiguous mixed groups, supported special states and native construction Cancel/Rally capabilities are projected independently of the local viewer. Local submenus/targeting controls are outside this canonical projection; groups whose result depends on the unimplemented classic portrait-rank comparator fail explicitly.
- The supported historical unlimiter installs real replacement pools for 8,192 bullets and 65,536 sprites, images and orders each. Existing live objects keep their identities; new objects use a separate stable native index segment. Rendering, fog snapshots and saves handle the enlarged pools. Other pool layouts remain unsupported.
- Map keys provides detected keys plus the full supported keyboard, with tap, hold and release controls. Physical keys and touch holds coexist. Inputs enter the same ordered stream as commands for saves, replay and multiplayer.
- EUD camera checks use classic 640×400 coordinates with 8-pixel alignment, independently of display size and zoom, including same-pass CenterView actions.
- Bounded zero-HP Command Center extended-owner records reproduce their supply/counter effects during loading, gameplay and replay. This does not emulate arbitrary memory corruption.
- AI script transport toggles control each owner's automatic recruitment and paid transport/detector production. Toggling automatic handling clears stale reservations while preserving explicit player orders and queued production. Authored EnTr/ExTr location scripts retain the full rectangle/elevation filters and issue real load/unload orders, including worker cargo, nearest eligible owned transports and seat reservations. These explicit commands operate independently of the automatic-transport flag; numeric opcodes 85/86 in a town script use the native 320-pixel town region. Automatic management remains a native demand-driven projection; original-script control-flow checks do not establish complete campaign playthroughs.

## Original maps

4 of 6 original EUD archives passed the recorded bounded checks. Failed maps are not counted as playable; initialization or executing relocated payload nodes alone does not qualify a map as runnable. Unsupported capabilities and unresolved interpreter/engine failures remain distinct classifications.

| Map ID | Result | Evidence / blocker |
| --- | --- | --- |
| G4Dqc2dr | Bounded pass | Passed the requested bounded checks; see per-run evidence. |
| r3h3hgy5 | Bounded pass | Passed the requested bounded checks; see per-run evidence. |
| xk9hpy5k | Unresolved EUD runtime gap | FAIL: EUD compatibility: unsupported memory read at 0x0051ABCC (trigger 0x1945CB3C, player 1, frame 2). |
| dDzjhH8B | Bounded pass | Passed the requested bounded checks; see per-run evidence. |
| 97RxyDYs | Bounded pass | Passed the requested bounded checks; see per-run evidence. |
| EndWar2014 | Unsupported authored capability | FAIL: EUD compatibility: unsupported memory write at 0x005A49DC (trigger 0x10036160, player 8, frame 2). |

See [the complete original-map report](../validation/eud-maps95.json) for unchanged input hashes, frame counts, actual actions, save continuation, replay parity and limitations. These are not completed winning playthroughs. The retained 40-map corpus classification is `{"runnable_smoke_pass": 39, "unresolved_eud_runtime_gap": 1}`. No additional downloads are implied by these reruns.

## Compatibility and validation

Save schema 8 preserves mutable EUD state, supported overlays and synchronized input, and reads ordinary older schemas. Independent build 94 saves are tested. Replays from this build retain required archive metadata and input commands. External classic EUD replays without that context are rejected before replacing a running game. Multiplayer/version compatibility is 95, Nearby 95 and room 70.

The ordered patch stack reconstructs prepared engine and generated sources byte-for-byte. ARM64 and x86-64 builds, full Java compilation, matching signing identity and 16 KB alignment are checked. Focused suites cover memory, VM, units, requirements, buttons, replacement pools and rendering, keys, camera, archive metadata and save/replay behavior. Retained suites cover ordinary UMS, campaign/integration, capacity, owners and interface input. Historical build 94 reports remain unchanged. The completed map inventories retain 2 unresolved runtime/engine findings and 1 unsupported-capability findings across both inventories; a map present in both inventories can appear twice.

Details: [VM](EUD_VM95.md), [memory](EUD_MEMORY95.md), [Flingy movement and sprite tables](EUD_FLINGY95.md), [units](EUD_UNITS95.md), [buttons](EUD_BUTTONS95.md), [requirements](EUD_REQUIREMENTS95.md), [replacement pools](EUD_POOLS95.md), [input and camera](EUD_INPUT95.md), [camera checks](../validation/eud-camera95.json), [pool and rendering checks](../validation/eud-pools95.json), [AI transport and scripts](UMS_AI95.md), [AI checks](../validation/ums-ai95.json), [archive metadata](EUD_ARCHIVE95.md), [release receipt](../validation/ums-release95.json).

## Limits

- EUD support is bounded; not every memory address, callback, script or map is implemented.
- Original-map failures remain visible in eud-maps95.json and are not counted as playable.
- Native x86 injection, DLL calls and arbitrary host-memory access are unsupported.
- Local EUD programs are evaluated through synchronized player inputs; arbitrary client-local program memory is not emulated.
- Current-button-set reads project the executing owner's canonical unit/group card. Local submenus, targeting, placement and replay controls are not emulated; portrait-rank-dependent ambiguous groups fail explicitly. Construction cards use documented IDs with the native Cancel/Rally capabilities, not an emulation of the hidden retail initialization helper.
- EUD CUnit addresses retain the classic 1,700-unit pool. Only the validated historical replacement layouts extend bullet/sprite/image/order pools; arbitrary pool sizes and live object layouts are unsupported.
- Execution and memory budgets remain explicit. Replacement pools do not enable arbitrary native pointer writes.
- AI automatic transport handling uses native demand-driven management rather than exact retail quotas or timing. Original-script control-flow coverage is not a completed gameplay test.
- No physical Android or two-phone radio test; no Android Gradle lint.
- Community runs are bounded simulation checks, not complete winning playthroughs.
- All multiplayer peers need build 95. Ordinary older saves remain supported; external classic EUD replays without recorded input/archive context are rejected.

Original game archives, downloaded community maps, private signing material and external executables are excluded from the source/APK. Existing bundled test-map assets and licenses are unchanged.
