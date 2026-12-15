# Independent review — test109

This note records independent design review and current build 109 validation.
Java popup, pre-launch detector and retained native UMS validation passed. The
final delivered-byte audit runs after sealing and records its result separately
beside the artifacts as `independent-archive-audit109.json`; this source note does
not attest to that later result. Keys Movement and Bounce Ball are excluded from
this implementation at the user's request.

## Recovery boundary

The existing `eud95_write` dispatch chain was reviewed independently before
introducing recovery. Its unsupported-address return paths do not mutate
canonical gameplay state before returning false. This includes the typed unit
writer, the generic field writer, command buffers, text, archive links, pools,
graphics, terrain, buttons, requirements, minimap/presentation and small session
fields. Diagnostic read/write attempt counts can advance on a rejected attempt.

The generic field writer validates every affected field before committing its
at-most-four changes. Its setters honor the validation-only flag. Packed CUnit
fields similarly validate their neighbors before mutation. A direct decoded EUD
SetDeaths operation therefore supplies the useful recovery unit: an unsupported
read or terminal unsupported write can be skipped without partial gameplay
mutation. An unsupported condition read can evaluate false.

This conclusion does not justify catching all exceptions. Native owner changes,
unit movement, live pool replacement, allocation and asset access can throw
through different paths. Multi-byte virtual writes can complete earlier bytes
before a later byte fails. Trigger decoding, linked-pointer traversal, budgets,
native actions, deferred graphics/terrain/pool/archive validation and persistent
read-only shadows remain outside the recovery catch. UI reads must not increment
the synchronized recovery count.

The staged implementation uses a distinct exception type only for terminal
unsupported memory access; direct pre-dispatch rejection handles unknown
opcodes and unusable player context. Recovery is opt-in and does not suppress
ordinary native exceptions. The counter saturates deterministically and the
last kind/address join saves and synchronization hashing.

Review follow-up implemented in the recovery branch: reject nonzero recovery
history in disabled or uninitialized EUD runtime state and reject nonzero
options in non-UMS snapshots, matching configuration and replay admission.
Ordinary UMS may retain configured options without executing EUD operations.
Solo and room restore callers also compare saved Java metadata with the native
authoritative option value before continuing.

## Wireframe reference limits

The pinned eudplib source demonstrates a 64-bit wireframe initializer and compact
8-byte descriptor copies. Its `Is64BitWireframe` documentation also warns about
graphic glitches. The pinned samase sources identify calls to
`grp_frame_header(grp, index, out1, out2)` and index hooks, but do not publish the
callee's frame-layout implementation. ShieldBattery exposes the legacy GRP
pointer as an opaque pointer in `DdsGrpSet`.

Those sources support investigating a bounded alternate allocation, but do not
prove an automatic 12-byte-to-8-byte runtime transition. The compatibility view
must derive pixels and offsets from real imported assets and map-authored
descriptors, validate its bounds, and describe its own supported contract. It
must not fake the map's architecture test or invent pixel offsets.

Primary references inspected:

- [eudplib wireframe.py, 979f2fb](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py)
- [samase_scarf dialog.rs, f1681db](https://github.com/neivv/samase_scarf/blob/f1681dbac8c7d1ac184dc84918ab7dd5771061ed/src/dialog.rs)
- [samase_scarf wireframe.rs, f1681db](https://github.com/neivv/samase_scarf/blob/f1681dbac8c7d1ac184dc84918ab7dd5771061ed/src/dat/wireframe.rs)
- [ShieldBattery scr.rs, 6a1c7a0](https://github.com/ShieldBattery/ShieldBattery/blob/6a1c7a035a758d188de3346002226ed69e772802/game/src/bw_scr/scr.rs)

## Additional bounded memory review

The infestation result column covers exactly 96 WORDs for units 106–201. The
existing native infestation order consumes that value; its new null-result
check precedes conversion mutations. The generic field writer provides packed
neighbor validation. The 33 exact four-byte DAT alignment gaps use the existing
saved and hashed overlay, without introducing a native consumer for those bytes.
Their addresses were independently compared with all 54 unit DAT descriptors
in the pinned caller-owned executable; every listed gap matches zero padding.

The resident image-GRP view maps the existing immutable imported buffers,
preserves shared-GRP aliases, exposes bounded allocations and rebases only the
declared frame data DWORDs. Independent review identified two loader masks
missing from the first proposal: declared count uses `count & 0x7fff` and each
resident data pointer uses `(raw & 0x7fffffff) + base`. The existing pinned
retail witness at 0x47AEFC–0x47AF21 was independently rechecked; the implementation
owner included both masks and their regression checks. Resident GRP bytes remain
read-only and persistent writes are caught by read-shadow validation.

The separate GRPArray pointer table accepts only exact nonempty owned allocation
bases. An alias changes subsequently created images; existing images retain
their prior GRP. A persistent validated override key records that an image type
has been remapped, including a remap back to its original GRP. Save validation
can therefore retain a prior owned binding for that type while preserving the
exact original association check for untouched types. This does not permit
arbitrary pointers or new sprite artwork.

Review found that an incomplete bitwise pointer write could otherwise be
followed by image creation using the prior valid alias. The final implementation
rejects creation while any GRPArray pointer shadow remains incomplete, before
unit RNG/allocation and before image allocation. Raw DAT reads still permit the
temporary shadow needed by map bit readers. This deliberately conservative
boundary includes creation of unrelated image types until the pointer write is
complete.

The proposed low repulsion allocation `[0x15000000,0x15007240)` does not overlap
trigger memory `[0x10000000,0x12000000)`, the new image-GRP arena below 0x10000000,
STR/pool memory beginning 0x191943c8, or existing Storm symbol views beginning
0x15021a00 and 0x1505adf8. It projects the same owned native repulsion grid and
unused-cell overlay. A saved layout tag must select exactly one arena, with no
alias: fresh sessions use the low allocation and pre-19 saves retain 0x76000000.
The tag must survive initialization, synchronization, candidate restore and
replay recording/start, including a legacy-layout recording made by engine 109.

Independent static inspection of the pinned retail executable's AI lookup at
0x45B170 confirms a full-DWORD zero sentinel with 16-byte original and 8-byte BW
index strides. A first-byte-zero sentinel would be incorrect for this reference.
It also confirms ID comparison precedes access to the selected entry point.
Consequently validating an unused entry point eagerly is stricter than the
consumer; bounded index traversal and the requested entry-point/execution guards
must remain. This is not evidence of complete newer-client AI behavior.

For AI Debug opcode 39, the retail dispatch at 0x45C3B7 reads a WORD destination,
uses the classic AI script text even for a BW thread, and calls the display
consumer at 0x48D1C0 before jumping. The display path prefixes the sender name,
uses color 7 for the local sender and 2 otherwise, has no recipient-mask filter,
and assigns a 7000 ms deadline. These observations independently support the
bounded implementation's destination/text checks and canonical text output.
They do not establish every replay/observer/team formatting variant.

The original Universe save-continuation check exposed four CUnit shield
construction-rate differences after free slots were reused as SCVs. Independent
byte-field decoding and allocation review confirmed that the ordinary unit
initializer intentionally leaves this rate unchanged for nonshielded units,
but older saves omitted it while a slot was free. The new schema retains this
one proven dormant field and synchronization hashing includes its live/free
values. A member initializer defines newly constructed objects without clearing
recycled slots. Earlier saves retain their historical zero fallback. This is
not a general expansion to arbitrary dormant CUnit memory. The existing EUD
replacement-pool retirement descriptors cover bullets, sprites, images and
orders; applying those descriptors to CUnit indices would be incorrect.

The canonical build 109 wireframe gate then passed 830 focused checks. The
unchanged original Universe completed 1200 strict frames, ordinary SCV movement,
visible authored wireframe changes, exact frame-240-to-720 save continuation and
1200-frame replay parity without graphics fallback or AI errors. The result is
bounded runtime evidence, not a complete map playthrough; see
[eud-wireframe109.json](../validation/eud-wireframe109.json).

## Numbered control groups

The authored UnderTower controls exposed 0x57FE90 after difficulty/speed
selection. Independent inspection of the pinned retail executable confirms
0x57FE60 as eight player rows of 18 groups, each containing 12 DWORD alpha IDs.
The first ten groups are Ctrl+number groups; the other eight retain recent
selections. Allocation masks the classic uniqueness byte to 31, while the group
consumer compares the full alpha-ID generation. The implementation intentionally
supports the ten numbered groups, current live classic-ID assignments, clearing
and reads. Arbitrary stale-ID injection, classic generation-wrap resurrection,
extended-unit IDs and the eight history groups are outside this bounded adapter.

Retail scans stop at the first zero. Recall removes invalid entries by swapping
within that visible prefix, leaving hidden slots after the terminator intact;
append writes at the first zero and can expose the remaining suffix. The new
adapter preserves those rules in the existing native control-group vectors,
which already participate in saving, hashing and replay. It does not add an
unconsumed memory table.

Review identified two necessary user-input details: packet 19 needed exact
three-byte network admission with mode 0–2 and group 0–9, and EUD group buttons
needed the native groups rather than the old independent local group list.
Owner authority remains in the outer command stream. Network batches are
validated before any batch mutates state. UI projection copies action state;
only authoritative commands mutate saved groups. A bounded local intent queue
survives the interval after outgoing input is drained but before it is applied,
so a rapid assign/recall/order sequence does not revert to an old group.

Restore review also found that decoding saved outgoing selection packets after
publication could throw on malformed extended IDs, while simulating them before
publication could use DAT flags from the discarded future. The final design
validates packet framing, operands and references on the isolated candidate,
then rebuilds derived UI prediction after the saved DAT is installed. Failed
restore retains the existing world and pending UI state. Network restore clears
device-local prediction; ordinary non-EUD group behavior remains separate.

Primary discovery references are
[EUD Book HotkeyedUnit](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/HotkeyedUnit.md)
and [teippi offsets](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h).
Exact retail instruction witnesses are retained in the current hotkey reference
receipt; static inspection is distinct from native gameplay validation.

Final current-source validation passed 9064 hotkey assertions, including the
drained-input, malformed restore, discarded-DAT and 256/257-intent boundaries.
The unchanged UnderTower map passed all six required contexts across both timing
profiles: the positive route selected and confirmed difficulty/speed, skipped
the tutorial, recalled its authored group through the actual UI/native path, and
retained exact save/replay behavior. Q-only and idle controls distinguish that
progress from bootstrap. Round-one combat remains unverified; this establishes
the bounded controls rather than a full playthrough. The authoritative receipts
are [eud-hotkeys109.json](../validation/eud-hotkeys109.json) and
[eud-undertower109.json](../validation/eud-undertower109.json).

## Retained coverage

Other completed current-build gates were inspected alongside their source
contracts: the common-memory suite covers real infestation, omitted-write
controls, resident GRP reads, owned alias remapping and rendered counterfactuals;
recovery covers all seven bounded kinds, strict defaults, fatal structural
errors, packed-write atomicity and continuation; migration admits 21 genuine
102–108 saves and verifies 7560 continuation frames; Room/Nearby validation
passes 2041 assertions including protocol/build rejection and all four option
masks. Source reproduction regenerates the frozen engine and wrappers
byte-for-byte. Their authoritative results are the individual current 109
receipts, not this review summary. Additional original-map controls and final
delivery gates are recorded separately when complete.

The current Java/native pre-launch detector passed 403 Java assertions and 162
exact admission-parity cases: 109 retained pack maps, seven new originals, five
new positive regressions, two bundled ordinary maps and 39 classifier fixtures.
All seven new originals and five new regressions expose EUD options; the two
bundled ordinary maps do not. Source/input stability is recorded in
[eud-detection109.json](../validation/eud-detection109.json). This is admission
and UI visibility coverage, not map gameplay coverage.

The current native retained UMS suite passed 1542 assertions across five routes:
map-owned settings/waits and exact save continuation, a five-wave defense win
with 40 combat deaths and 1441 frames of exact replay parity, ordinary move-command
defeat, 2400-frame two-player lockstep with both command streams, and recycled
ground/flying unit slots. Source, game-archive and regenerated-fixture stability
are recorded in [ums-retained109.json](../validation/ums-retained109.json).

The production popup completed 1533 assertions, eight prepared-room cases and 17
rendered captures against current app 109, with source and input stability
recorded in [eud-options109.json](../validation/eud-options109.json). Its native
asset extractor is an explicitly pinned retained input; no native simulation is
executed by the UI harness. Enabled switches, guest locks, portrait/wide layouts,
and English/French/German/Russian layouts were visually checked. All new controls
and both recovery warnings fit. Initial review found the old Russian footer
wrapped over the UTF-8 instruction; the approved shorter Russian sentence was
applied and the complete UI run repeated. Both Russian footer sentences are now
visible. New 109 option labels currently use English fallback in other interface
languages; this is not a complete localization claim.
The popup harness checks independent option bits, default strict/classic mode,
per-map persistence, host and saved-match locks, local text language, ordinary
map visibility, warnings and multiple viewport shapes. Historical 107/108
runners and evidence remain unchanged. The UI transport and Android Canvas are
host adapters; this is not physical-device or full-playthrough evidence.
