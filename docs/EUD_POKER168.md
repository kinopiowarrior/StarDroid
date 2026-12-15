# Poker Defense 7.1.4 investigation, build 168

**The uploaded map is still not playable.** This release adds bounded EUD compatibility improvements and moves its strict failure from frame 2 to the initial hand. It does not bypass the remaining error or claim working card exchange, waves, payouts, or a full playthrough.

The unchanged uploaded `[EUD]Poker Defense 7.1.4.scx` is 2,211,464 bytes, SHA-256 `9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f`. It contains five human slots and three computer slots. This is a different map from the earlier Poker SOLO compatibility fixtures. Neither the map nor retail game assets are included in this source package.

## Reproduction and remaining failure

Start a **new** game using **Custom Game → Use Map Settings → EUD options → 64-bit wireframes**. Turn **Continue after EUD errors** off. The wireframe option is the existing EUD memory-layout setting; it is independent of Classic/Remastered graphics. It is not selected automatically by this update.

Without 64-bit wireframes, the map writes incompatible GRP header bytes and fails strict immutable-header validation at frame 2. With the expanded layout it reaches its difficulty controls, then displays `Poker Start`, lives 30, timer 60, and the five first-hand card units.

The next strict failure is a persistent write to `0x0060BBBC`: CUnit slot 1352, offset `+0x94`, on a live player-one Zealot. The read-only shadow changes from `0x0A00004D` to `0x0A000025`: button-set ID 77 becomes 37 while cloak and movement bytes remain unchanged. This requests the Zergling command card for that individual Zealot. The current engine derives each unit's card from its type and state and does not retain independent per-unit button-set replacements. The write does not restore the original word before the trigger pass ends.

Production work stops at this boundary. There is no blanket writable-memory fallback, ignored-error path, fabricated data, or modified map. Ordinary card input, subsequent rounds, and this map's save/replay continuation remain blocked and unverified.

## Bounded engine changes

- Expose the portable session's read-only `GameData.save_hash` word at `0x006D0F60`, matching the native replay header's existing zero value. The map's room-name scanner reads a DWORD across the end of the 24-byte room name. Adjacent unknown words remain unsupported.
- Support the first 188 bytes of the `orders.dat` weapon, technology and animation columns, using per-game overrides and the actual native spell, iscript, ordinary command and AI consumers. The native 189th entry remains available internally; its EUD byte is not exposed because a full word would overlap unverified padding. The map intentionally changes FireYamatoGun's weapon to Arclite Shock Cannon, removes technology requirements from several orders, and changes its animation to GndAttkRpt.
- Accept bounded signed live CUnit HP and shield values. This map sets a control unit's HP to −378 and shields to −5. Values below raw −`0x01000000` are rejected, as are values whose maximum-stat difference could overflow signed native arithmetic. This does not claim arbitrary signed-DWORD support.
- Accept an exact, unchanged, order-byte-only clear on a previously used unit record already returned to the native free list. A nonzero generation proves previous use. Virgin preallocated records, unallocated records, owner writes, nonzero orders and combined-field writes remain rejected. This is an idempotent no-op, not resurrection or a raw unit-memory store.

The mappings follow the existing typed adapters and per-game DAT persistence. There is no campaign AI policy change. Default order values remain the imported originals; an EUD map must explicitly change them.

## Continuation compatibility

The new adapters are controlled by a per-state capability. Fresh games enable it. Genuine engine 160/161 replays and saves with schemas up to 25 retain the old behavior, including unsupported-operation recovery counters. Schema 26 persists the capability transactionally. Failed validation cannot change the live game. New saves can preserve either capability value.

Replay engine 168 accepts the older recordings through their legacy path, including checkpoint seeks. Ordinary games retain their previous world hash. New enabled EUD games include a capability tag in the network hash; nearby/room protocol build 168 rejects an incompatible peer before simulation. This prevents a replay or save recorded under the old mappings from silently changing meaning.

## Validation

Run the original-map diagnosis with:

```sh
python3 tests/run_poker168.py --data /path/to/retail-mpqs --map '/path/to/[EUD]Poker Defense 7.1.4.scx'
```

`validation/poker168.json` binds the exact unchanged map, source files, executable and logs. Its `validationPassed` means that the expected strict failures and startup progress were reproduced. **`mapPlayable` and `fullPlaythrough` remain false.** The matrix includes the legacy capability path, the incompatible classic wireframe layout, and Modern/Classic timing with expanded wireframes. No simulation input or memory mutation is injected by this probe, apart from explicitly selecting the legacy capability for its legacy-control case.

Separate source-bound reports cover:

- `validation/eud-orders168.json`: typed field boundaries, live native spell consumers, signed-stat boundaries, removed-record lifecycle, ordinary defaults, and persistence.
- `validation/eud-capability168.json`: schema 26 admission, transactional rejection, saved capability and continuation.
- `validation/eud-legacy168.json`: recordings and schema 25 saves exported by the actual previous engine, including recovered formerly unsupported EUD operations and replay seeks.
- `validation/source-reproduction168.json`: fresh ordered-patch reconstruction against the released source inventory.

Host simulation is not an Android device test. No performance or complete map-playability claim is made.

## Primary layout evidence

- `neivv/teippi`, commit `05c006c2f74ad11285c39d37135aed03d1fb8806`, `src/game.h`: packed `GameData` layout at `0x6D0F44`, room name and following save hash. The existing portable replay writer independently stores zero in that header word.
- The same pinned repository's `src/unit.h`: signed HP and shields at CUnit `+0x08` and `+0x60`.
- `bwapi/bwapi`, commit `d727fed68558c506163048ea889131d8cbb33915`, `CUnit.h`: unit field layout and signed HP.
- `EUD-book` field definitions for orders targeting (`0x665880`), energy/technology (`0x664E00`) and animation (`0x664D40`), checked against the actual imported DAT defaults and this map's trigger operands.

These layouts justify only the listed adapters. The remaining per-unit `+0x94` button-set replacement requires separate state, lifecycle and command-card support.
