# Classic CUnit status timers (test108)

Nine classic CUnit timer bytes now accept persistent EUD writes on allocated live units. The native game already reads these fields; the bridge now commits their authored values instead of leaving an unsupported read shadow. This is a general memory mapping, with no map-name exceptions.

| Offset | Field | Existing native behavior |
| --- | --- | --- |
| `+0x114` | Defensive matrix | Expiry removes remaining matrix absorption and its images. |
| `+0x115` | Stim | Weapon cooldown and normal movement-speed calculation consult the byte; expiry refreshes movement speed. |
| `+0x116` | Ensnare | Weapon cooldown and normal movement-speed calculation consult the byte; expiry removes its image and refreshes speed. |
| `+0x117` | Lockdown | A nonzero byte disables the unit; expiry runs the existing disable cleanup. |
| `+0x118` | Irradiate | Every status tick, including the final one, deals irradiation damage; expiry clears source attribution and the image. |
| `+0x119` | Stasis | A nonzero byte disables the unit; expiry restores the type's invincibility setting and runs disable cleanup. |
| `+0x11A` | Plague | Every status tick deals nonlethal plague damage unless invincible; expiry removes the image. |
| `+0x11B` | Storm suppression | A nonzero byte suppresses another Psionic Storm splash hit until it expires. |
| `+0x124` | Maelstrom | A nonzero byte disables the unit; expiry runs the existing disable cleanup. |

The base is `0x59CCA8`, with a `336`-byte stride. Each timer accepts all unsigned byte values, `0..255`. Its normal status tick runs when the unit's existing `+0x122` phase reaches eight. A write preserves that phase, so the next tick may be fewer than eight frames away. Maelstrom shares a DWORD with an unused byte and acid-spore state: only its low byte is newly writable; neighboring edits remain unsupported. Destructive readers can temporarily shadow unsupported neighboring edits and must restore them before the trigger pass ends.

These stores have raw memory semantics. Setting a timer alone does not create an overlay, pay a spell cost, set the flags normally supplied by a cast, assign an irradiating caster, stop movement immediately, or eagerly refresh movement-speed caches. For example, a raw stasis timer disables the unit but does not itself set invincibility. Writing zero directly bypasses the `1 -> 0` expiry handler: an existing stasis cast can therefore retain its invincibility/overlay until another native cleanup path runs. Likewise a raw storm byte is a repeated-hit guard, not a request to create a storm.

Already-active spells are useful targets: shortening their timers preserves their cast setup and lets the normal engine expire them. Overlapping lockdown, stasis and maelstrom timers remain independent; expiry of one does not release the others. Completed hidden units retain ordinary timer behavior. Pending-death, retained-dead, free and unallocated records do not acquire timer mutation support; unchanged stores keep the existing allocated-record no-op rules.

All timer bytes and their phase were already serialized in schema18. Save layout is unchanged. EUD lockstep hashing now includes these nine bytes and phase for live and retained-dead units. Dormant phase is included because it determines the next tick after a later timer write. The containing release must use the new room protocol when integrating this changed hash.

## Evidence and tests

`tests/inspect_eud_status108.py` checks 33 exact instruction witnesses in the caller-supplied classic executable, SHA-256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. The PE is read as data, never executed. The status routine begins at `0x492F70`; the native phase gate is at `0x4EC335`; the storm hit consumer reads `+0x11B` at `0x48B5DE`. The pinned [Teippi CUnit declaration](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.h) independently identifies all nine `uint8_t` fields. This material is reference evidence, not imported implementation code.

`tests/run_eud_status108.py` builds a native regression against caller-supplied game archives. It exercises all 256 byte values for each field, packed and masked writes, acid-spore preservation, restored destructive reads, allocation/lifecycle guards, live/dead and dormant phase hash coverage, active spell expiry, the raw-zero distinction, real irradiation/plague/storm damage, native speed/cooldown consumers, overlapping disables, a real Move order that waits while disabled and resumes after expiry, and the main simulation's eight-frame cadence.

`tests/create_eud_status108.py` creates original CC0 positive and omitted-write control maps. The positive map applies all nine timer bytes to Raynor over several trigger phases. Tests require actual health loss, disabled state and changed weapon cooldown compared with the control. Both timing profiles run in solo and network modes; saved games continue through the remaining phases, and replays reproduce every timer byte and per-frame hash from available viewpoints. These scenes establish bounded behavior and determinism; they do not establish complete playthrough compatibility for the community map corpus or physical Android behavior.
