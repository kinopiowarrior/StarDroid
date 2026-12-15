# Beacon storage continuity in build105

Creating a beacon now initializes its own three native union fields (`unknown_00`, `unknown_04`, and `flag_spawn_frame`). This fixes a save-continuation defect exposed by the unchanged Bounce Ball map: a beacon could reuse a former carrier slot and inherit intrusive-list sentinel addresses as serialized integers. An immediate checkpoint restored exactly, but later allocations produced different pointer fragments in the continued worlds.

The change applies to the six special beacon types, 194 through 199, at native type initialization. It does not clear the whole union or free pool. The existing codec still saves and restores active beacon values, including nonzero values. Capture-the-flag state remains in its separate `ctf_placed105` and `ctf_carrier105` fields; owner transfers retain that state. There is no new save field or schema migration.

This is a deterministic native storage contract. The three reserved values have no current game-engine consumer and are not newly exposed as classic EUD memory. The change does not claim that zero is the reserved-byte default of every retail beacon implementation.

`tests/create_eud_beacon105.py` generates six original CC0 scenes. Each scene removes an actual Carrier, allocates a Marine to consume the free-list head, then creates a beacon in the retired Carrier slot. `tests/native_eud_beacon105.cpp` checks zero initialization, exact checkpoint continuation across the reuse, recorded replay from two viewpoints, and preservation of nonzero active values through save/restore. Both classic and modern timing profiles are tested. The separate original-map control gate remains responsible for Bounce Ball coverage.

Run the reproducible gate with:

```sh
python3 tests/run_eud_beacon105.py --data /path/to/game-data1161
```

The report is `validation/eud-beacon105.json`. It binds the full native source inventory, generated fixtures, binary and supplied asset hashes. Private game assets are never bundled with the fixtures.
