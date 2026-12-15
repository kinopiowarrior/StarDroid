# Remaining EUD work after test104

Support remains partial. New implementations apply to shared engine state;
original map archives and authored triggers remain unchanged.

| Original map | Current boundary |
| --- | --- |
| Bounce Ball | The pause allowance table now has actual shared Pause/Resume behavior. The next write is `0x006C9884`, within Flingy movement-control bytes. The table is already mapped: subtracting `0x200` from `0x02020100` produces `0x0201FF00`, and the value guard rejects byte 255. Admitting this temporary value requires checking the real consumers. |
| Random Hero Defense | Modern timing passes the raw image-remapping write. It next tests right-button capture bit `0x08` at `0x006CDDC0`. This field also has motion/capture semantics absent from the current synchronized input records. See [mouse evidence](EUD_MOUSE104_INVESTIGATION.md). Classic retains its separate authored timing guard. |
| Sniper Sanctuary | `0x0059CC78` is the last disconnect-window timestamp, paired with the countdown at `0x0059CC80`. The map intentionally edits both. Actual player-drop-and-continue behavior is missing, so these writes remain unsupported. See [Sniper evidence](EUD_SNIPER104.md). |
| Keys Movement | Solo and unobstructed multiplayer pass four-direction checks. Collision with an idle peer leaves the character off-grid and the original W branch selects the center. The obstructed required multiplayer case remains failed; no engine fix or map edit is claimed. |
| God Tower Defense 4/5 | Sight 12 and hallucination rendering remain supported. Authored controls and full playthroughs remain unverified; Classic timing guards are separate. |
| Universe | The newer-client/64-bit layout diagnosis remains provisional. The existing authored player-context guard is not bypassed. |
| Binggeul Turret Defense | Test103 passed bounded Classic/Modern movement, save, replay and viewpoint profiles. Test104 results are recorded in its corpus reports; these remain bounded tests rather than winning playthroughs. |

Other open areas include arbitrary world-sprite pixel allocations, full newer
client layouts, arbitrary custom dialogs/UI callbacks, automatic path rebuilding
after terrain changes, the complete capture-the-flag lifecycle, remaining
animation/weapon effects and allocation fields, some chat recipient modes,
map-authored replay controls, and arbitrary Windows machine code/DLL execution.

An individual blocked address can be inside an already mapped table: rejected
values and missing consumer behavior must be distinguished from missing memory
storage. Constant/no-op values are not used to conceal those boundaries.
