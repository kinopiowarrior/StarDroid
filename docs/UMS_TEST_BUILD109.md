# EUD test build 109

Test109 continues from the exact delivered test108 source. It targets useful
shared EUD behavior and the seven new user-provided maps. The original map
archives remain unchanged. Keys Movement and Bounce Ball are deliberately
left for later, as requested.

## Map options

Open **EUD options** above an EUD map's thumbnail before starting a match.
The timing profile and text-language controls remain available. Two new
settings are independent of the timing profile:

| Setting | Meaning |
| --- | --- |
| Classic / 64-bit wireframes | Selects the bounded wireframe resource layout used by the map. Use **64-bit wireframes** for the tested Universe original. This does not enable all Remastered memory layouts. |
| Continue after EUD errors | Default off. Skips selected unsupported trigger operations when a safe boundary is known. A skipped condition evaluates false; a skipped action has no effect. The map's logic may break. |

The host owns these settings in multiplayer. They are saved with the match
and cannot be changed while resuming it. Each device keeps its own text-language
preference. Confidently ordinary maps still hide EUD options and provide
**Text language** in the thumbnail's map-info popup. Choose **한국어 (Korean)**
for legacy Korean text; valid UTF-8 continues to take priority.

Recovery is deliberately limited. Invalid trigger links, malformed structures,
execution limits, unsafe partial native actions and invalid persistent resource
state still stop the match. **Diagnostics / credits** shows the skipped-operation
count. Surviving with recovery enabled is not proof that the map works correctly.
See [the exact recovery boundaries](EUD_RECOVERY109.md).

## Shared compatibility changes

| Area | Bounded behavior |
| --- | --- |
| Universe wireframes | Exposes real expanded descriptors and shifted pixel data for the eudplib 64-bit initializer, then renders the compact descriptors installed by the map. |
| AI debug command | Supports the bounded message-and-jump command; EUD text uses the canonical per-view buffers. |
| AI script tables | Validates the selected script's entry point when it is used. Unused records with staging bytes no longer reject unrelated valid scripts. Bounds and termination checks remain. |
| Unit infestation data | Adds the 96-entry infestation-result column and connects it to the existing Queen infestation behavior. |
| Resident image data | Exposes bounded resident bytes derived from the imported GRPs. Image references can be remapped to known owned GRPs; existing images retain their bound resource. |
| Data-table padding | Exposes 33 verified four-byte alignment slots as saved, hashed scratch memory. These bytes are not presented as live unit fields. |
| Game-speed field | Exposes the engine's fixed fastest setting and accepts writing that same value. Other speed changes remain unsupported. |
| Repulsion-grid pointer | Fresh matches use a lower owned allocation that older partial pointer readers can represent. Older saves retain their previous address layout. |
| Reused unit slots | Saves retain the dormant shield-construction rate that later allocations can expose; synchronized hashes cover that value. |
| Numbered control groups | Adds the ten manual groups for each of eight players, backed by the existing saved and hashed native groups. Authored live-unit assignments feed ordinary group recall; sparse slots retain their documented prefix behavior. |

The text and briefing corrections from test106, the map-options behavior from
test107, and test108's timers, commands and selection fixes are retained.
No arbitrary Windows instruction execution, DLL callbacks or invented graphics
pointer targets are added.

## Original-map evidence

The seven new uploads have a separate [map assessment](EUD_UPLOADED109.md).
It distinguishes strict startup, meaningful authored controls, saved continuation,
exact replay and recovery-only continuation. Team Micro's native code injection
is outside this target. Inclusion in the separate maps ZIP is not a compatibility
pass or a change to the original author's license.

UnderTower's separate control test follows its original difficulty and speed
menus, skips the tutorial using its authored key input, and checks its assigned
numbered group. See [the control-group contract](EUD_HOTKEYS109.md) for the
supported memory layout and limits. Round 1 and tower purchases still need
gameplay verification.

Complete winning playthroughs, physical Android controls and multi-phone radio
tests remain separate from the native and host-UI checks. Historical reports
retain their original build and scope; this release does not relabel the entire
old corpus as newly tested.

## Saves and multiplayer

Save schema19 stores the new settings, recovery diagnostics, repulsion
address layout and dormant shield-construction rate in free unit slots.
Older formats did not store the latter value and restore it as zero.
Genuine older saves default to strict classic wireframes and
retain the legacy repulsion address. A fresh match uses the lower address.
Replays carry the corresponding settings and layout explicitly.

**Use test109 on every multiplayer device.** Room protocol78, Nearby109 and
replay engine109 identify this simulation version. Earlier multiplayer builds
are rejected before simulation.

## Release validation

Final acceptance and the exact remaining limits are recorded in the
[checklist](EUD_CHECKLIST109.md). Current native, UI, map, migration, protocol,
source-reconstruction and Android packaging receipts accompany the source.
They bind their source and input hashes to the delivered artifacts.

The map pack contains **121 maps: 35 unchanged community originals and
86 regression maps**. It retains all 109 maps from the previous pack and adds
the seven uploads plus five positive mechanism tests. The recovery regression
explicitly requires the error-continuation option.

The source and maps are separate from the APK. Caller-owned game archives,
executable reference bytes, signing material and private captures are excluded.
The final independent archive audit is delivered separately as
`independent-archive-audit109.json`, so its artifact hashes do not require
editing the source archive after it has been sealed.
