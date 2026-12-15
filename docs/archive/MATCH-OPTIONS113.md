# Match Options in test113

Custom and multiplayer setup store a shared `matchOptions113` mask. Campaign
initialization leaves it zero. The two existing larvae controls are now match
rules: bit1 selects larvae across hatcheries; bit2 morphs one larva per press.
Bit4 starts idle human workers harvesting nearby minerals; bit8 enables smart
casting. Hero Mode keeps its existing separate setting and UMS restriction.

Automatic harvesting runs only during frame-zero configured initialization,
before recording begins. It uses existing completed workers, an owned active
resource depot and reachable nearby minerals. Both normal idle worker orders
(Guard and PlayerGuard) are eligible; active orders, queued orders, carried
resources and computer/rescue owners are left alone. Resource choice uses stable
unit IDs, distance and the number already assigned to each patch. No resources
or units are created. Replay initialization repeats the same startup operation.

Smart casting handles finite targeted spells in the simulation command path.
Each command chooses one eligible caster, with research, owner, target and energy
checks. Current and queued spells reserve their outstanding energy. Nonqueued
repeated commands choose another available caster instead of restarting a busy
caster. The visible selection and unrelated army orders stay intact. Area spells
retain their exact destination. Existing authored order queue flags still apply.
Continuous medic healing, group Stim/cloak, transformations and ordinary army
orders retain their existing behavior. Attached Comsat Stations can now issue
Scanner Sweep through the normal command-card path in either casting mode.

The native configured initializer validates mask0..15. Local commands27/28 no
longer mutate larvae behavior after setup. Saves use schema22 and require an
exact matching mask; genuine older saves require mask0. Replay113 stores the
mask in its checked footer. Network hashes include every nonzero mask; zero
preserves the prior hash contribution for genuine schema21 migration checks.
No per-caster reservation fields or new simulation command opcodes are needed:
reservations derive from the existing orders, which already save and replay.

Tests:

- `tests/run_match_options113.py --data CORE_MPQ_DIR` exercises actual production
  initialization, spell commands, larvae selection/morphing, resource delivery,
  save/restore, replay/seek and independent peer views.
- `tests/export_migration113.py` and `tests/run_eud_migration113.py` use genuine
  delivered112 snapshots and compare their 120-frame continuation in113.
- `tests/create_match_options113.py` creates the original CC0 scenario fixture.
  The caller supplies the original game archives; no game assets are included.

These are host-native and Java checks. They do not claim testing on a physical
Android device or over an actual wireless multiplayer connection.
