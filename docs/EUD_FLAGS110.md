# Common raw status flags — test110

Three additional bits of classic `CUnit+0xDC` are writable:

| Bit | EUD use | Native behavior |
| --- | --- | --- |
| `0x00000400` | Raw disable / doodad-state flag | Disables native order acceptance, running movement/orders and detection. Clearing it restores those checks, subject to other active disables. |
| `0x10000000` | `CUnit.set_speed_upgrade()` / `clear_speed_upgrade()` | Participates in normal speed, acceleration and turn-rate calculations. |
| `0x20000000` | `CUnit.statusFlags` cooldown-upgrade flag | Participates in normal weapon cooldown calculation. |

These are raw status stores. They do not research an upgrade, change player
upgrade levels, add overlays, pay costs or immediately refresh movement caches.
The speed bit becomes visible in cached speed when an ordinary native speed
refresh runs. The authored test uses normal stim-timer expiry as that refresh;
the control runs the same expiry without the flag. Existing structural limits
on air/building/burrow/cargo and animation-owned bits are retained.

The native test checks masked and combined writes, unchanged neighboring bits,
no invented costs/overlays/cache refresh, native order and detection predicates,
an actual disabled Move order and its resumption, a real authored speed-refresh
sequence, cooldown calculation, invalid adjacent bits and dead/free records.
Positive and omitted-write fixtures run under both timing profiles in solo and
network cadence, with save continuation and exact-frame replay checks. No state
or save schema was added; the flags already belong to canonical saved/hashed
unit state.

Primary authoring reference:
[armoha/eudplib CUnit](https://github.com/armoha/eudplib/blob/main/src/eudplib/scdata/cunit.py),
Git blob `6049d2158b2fae005072518466e705a1edcbd8b1`.
The disabled bit is verified separately against pinned retail instructions and
[Teippi UnitStatus/IsDisabled](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/unit.cpp).
Eudplib labels bit`0x8` Disabled and uses it for `power()` / `unpower()`. That
label does not match the retail/native disable predicate (`0x400`). Bit`0x8`
remains unsupported; this change does not remap bits or claim those helper
semantics.
`tests/eud_flags110_reference.json` records the field and helper contracts.
The implementation is the ordered `native-eud-flags110.patch`.
Run `tests/run_eud_flags110.py --data CORE_DIRECTORY --compile-lock LOCK_PATH`
against the final engine to generate current evidence.

## Other audited common APIs

`CUnit.cgive` remains unsupported as a complete helper. Its owner-byte write is
followed by manual changes to per-player linked-list roots and neighboring unit
links. The engine's owner-byte handler already performs a typed native ownership
transfer; simply allowing the later writes would corrupt the lists. Correct
support needs a bounded raw owner/list transaction with validated final links
and the appropriate ownership/count behavior. Direct owner-byte transfers and
ordinary Give Unit triggers retain their existing supported semantics.

`CUnit.currentButtonSet` persistent writes also remain unsupported. The engine
currently derives the per-unit command-card identity from native state; a raw
stored override needs verified reset points, selection/UI consumers and save
lifecycle behavior. The existing bounded global BUTTON/BUTTONSET edits are a
separate supported mechanism. Neither gap calls for a Windows emulator, but
neither can be fixed by accepting unused bytes.
