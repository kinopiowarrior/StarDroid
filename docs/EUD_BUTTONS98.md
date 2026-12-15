# EUD command memory and native callbacks — test98

Button definitions now remain raw shared memory until a real UI consumer uses them. This fixes the global validation failure caused by an expanded Engineering Bay card overlapping the first Covert Ops record. The change applies to all maps and all 250 button sets; it has no map-name checks.

## Raw storage versus consumption

Trigger and snapshot admission still reject words outside the bounded original BUTTON/BUTTONSET address range. They no longer interpret every inactive pointer, count, icon or callback. Saved definitions round-trip unchanged, including temporary incomplete definitions and aliases. Sparse overlays remain canonical shared state; decoded presentation bytes are a derived cache.

A selected card reads the low 16 bits of its count, exactly as retail459248 does. Counts above 64 remain an explicit adapter bound. Only rows actually reached by the original nine-dialog cursor are decoded. Supported byte-aligned pointers are allowed; address arithmetic uses 64 bits before checking the bounded storage. A zero-count card does not consume its pointer.

Each reached row validates and evaluates its requirement. The requirement receives the low 8 bits of the stored 16-bit argument, as verified at45925C; high bits remain intact in memory. Hidden rows do not consume their icon or action. A visible row beyond position 9 prevents later rows from being reached. Duplicate positions use the next remaining dialog. Visible icons are checked against the native command atlas.

An unsupported action can be displayed as an authored button, but clicking it fails explicitly. It is never replaced by Stop or a no-op. Disabled buttons do not execute their actions. Hardware hotkeys and Escape refresh the current authored card before dispatch, while touch continues to check the refreshed command token. This prevents a map edit between render and input from executing a stale callback.

## Added native behavior

Carrier/Reaver Move uses ReaverCarrierMove on ground and Follow on a unit. Their distinct Attack callbacks retain CarrierAttack and ReaverAttack for unit targets and AttackMove for ground. Suicide Attack retains AttackDefault for both target types, letting the actual unit's native orders decide the effect. Carrier Stop and Reaver Stop emit their exact separate packets 27 and 28. Nydus exit placement uses order 46 and preserves its authored unit-type argument.

New requirement identities cover Nydus exit linkage, matching selected burrow states, Hatchery/Lair/Hive larva/rally controls, interceptor/scarab availability, single-selection missile production, Lurker Aspect, and ordinary cloak/decloak selection state. Ammo absence leaves the attack button disabled. Native costs, permissions and order handling remain authoritative.

The stock identity inventory is now 64 of 67 requirements and 56 of 60 actions. The remaining identities are replay controls and COP/flag placement. Identity coverage is not a claim that every game-state/argument combination or every EUD map is supported.

## Verified remaining stock callbacks

The remaining callbacks stay explicitly unsupported when consumed. The raw definitions still survive admission and saves, under the same rules as any other inactive callback.

| Identity | Original behavior | Missing native dependency |
| --- | --- | --- |
| Requirements `4DEAC0`, `4DEAF0`, `4DEB40` | Show replay play/pause, speed-up and slow-down only for the replay controller; speed rows also depend on pause and speed limits. | Shared local playback control state between native command cards and Android pacing. |
| Actions `4DF2C0`, `4DF260`, `4DF300` | Emit the ten-byte replay-control packet `0x56`, carrying pause, speed index and multiplier. | Actual replay command routing, rate changes, pause and seek preservation. These cannot be mapped to ordinary live-game commands. |
| Action `423E90` | Opens order155 placement with the selected unit's type, ignoring the callback's authored type argument. | The complete flag-beacon relocation and flag lifecycle described below. |

The original order155 dispatch resolves to `4E3FB0`. After checking building placement, that routine moves the beacon with finder, occupancy and visibility updates. Successful placement also stores button set228 in the individual unit's `+0x94` field. Both success and rejection return to CTFCOPInit153. At frame600, CTFCOPInit creates a real Flag unit215 and changes to CTFCOPStarted154, whose nearby-unit processing handles flag returns and captures.

The native engine currently projects `CUnit+0x94` from ordinary unit state and does not retain that independent one-shot button state. CTFCOPInit/Started and flag pickup/capture are also incomplete. Consequently a placement-only alias would produce an incorrect repeatable control and omit its flag lifecycle. This release leaves the callback unsupported rather than equating it with an ordinary building or an empty order. The existing marker behavior is not a claim of capture-the-flag support.

The executable was inspected statically. The retained witness test pins the dispatch entries, placement callback, per-unit button clearing, frame600 flag creation and replay packet construction; those witnesses identify the remaining work and do not count as implemented behavior.

## Evidence

`tests/inspect_eud_buttons98.py` compares exact instruction bytes against the supplied SHA256-pinned 1.16.1 executable without executing it. `tests/native_eud_commands98.cpp` exercises raw overlapping definitions, snapshot rewind, bounded consumption, hidden/sentinel rows, malformed reached rows, live input updates, native packets and orders. `tests/audit_eud_callbacks98.py` separately inventories the original 250 sets and 896 rows.

During development, the unchanged Zombie original got beyond the old command-card startup rejection. Final map outcomes, including later runtime dependencies, are recorded separately in the corpus report. This document does not claim a completed playthrough or physical Android test.
