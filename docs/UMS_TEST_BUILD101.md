# StarDroid 1.1.1 UMS test101

Test101 extends the shared EUD compatibility runtime using pinned GitHub tools,
original-engine evidence and unchanged maps. No map name or hash selects a
replacement trigger program. Overall EUD support remains partial.

## Changes

- Added mutable virtual Storm archive-list links and actual implicit resource
  search in the committed order. Valid permutations work generically; incomplete
  pointer readers and malformed lists cannot become saved state. Explicit map
  resource reads retain their selected source.
- EUD replays retain their original compressed map archive. Admission checks
  content identity, decoded scenario and metadata before replacing the current
  game. Save validation uses immutable imported asset baselines even after a
  map changes archive priority. The replay envelope is 128 MiB, with separate
  bounded sections, including 32 MiB for the original compressed archive.
- Connected the chat editor's open/close lifecycle to ordered, recorded input.
  EUD chat-state reads use the current trigger owner and recorded solo/network
  mode. Cancellation, empty submission, suspension and resume clear the state.
- Added all 96 unit-ramp and 12 minimap palette bytes, including their shared
  packed word. Native sprite, cloaking, flag-color, icon and minimap consumers
  use the per-map overlays. Adjacent viewer-relative/padding bytes must be
  restored by destructive readers. Palette state is validated, synchronized,
  saved and replayed.
- Supported energy and owner-preserving primary-order edits while Die is still
  pending and the unit retains its native memberships. Once cleanup removes
  those memberships, resurrection-style edits remain rejected. The raw secondary
  position DWORD follows actual order-change/reset semantics; dormant secondary
  state, target and order identity survive saves and slot reuse.
- Preserved every raw byte in both unit weapon-ID columns. Native weapon use
  still rejects unimplemented IDs. Added per-map raw orders.dat enemy-targeting
  and queue-eligibility columns, connected to all seven native consumers.
- Added the read-only, 171-stride virtual flight-repulsion grid and the corresponding
  CUnit metadata, projected from the actual native grid. Restoring readers work;
  arbitrary grid writes and the unproven final partial DWORD remain unsupported.
- Added executable conformance scenes using the exact audited upstream eudplib
  jump-table serializer at 593, 594 and 4096 entries. These layouts already worked;
  the fixtures verify dispatch, live mutation, saved continuation and replay.

Detailed scope: [GitHub tools](EUD_GITHUB_TOOLS101.md),
[archive search and replay](EUD_ARCHIVE_LIST101.md),
[palettes](EUD_MINIMAP101.md), [chat](EUD_CHAT101.md),
[unit lifecycle](EUD_UNIT_LIFECYCLE101.md), [orders](EUD_ORDERS101.md),
[flight repulsion](EUD_REPULSE101.md), [raw weapon IDs](EUD_STAGING101.md),
and [retained animation](EUD_ISCRIPT101.md).

## Maps and validation

The separate map ZIP contains 28 unchanged originals, including the three new
user-supplied maps, plus 23 positive CC0 regression scenes and their instructions.
Intentionally malformed negative fixtures remain in the source tests. The pack
includes exact source identities, hashes, declared profile results and known
failures. Maps are separate from the APK and matching source ZIP.

The authoritative scheduled results are [Classic](EUD_CORPUS_RESULTS101.md)
and [Modern](EUD_CORPUS_RESULTS_MODERN101.md). Classic covers all 28 originals;
Modern covers 11. Acceptance verifies every previously passing test100 Classic
and Modern mode. Original maps remain in the download when checks fail.

| Profile | Originals checked | Passing bounded profiles | Preserved passing modes | Human viewpoints | Exact replay frames |
|---|---:|---:|---:|---:|---:|
| Classic | 28 | 16 | 47 | 82 | 81,054 |
| Modern | 11 | 3 | 9 | 12 | 16,800 |

All 56 previously passing modes were preserved. The profile rows overlap in
original maps; their passing-profile counts are not distinct-map counts. All
three newly supplied maps still reach later unsupported operations, detailed
in the profile reports and remaining-gap diagnosis.

These are bounded gameplay, selected input, save-continuation and exact replay
checks from declared human viewpoints, with other peers idle. They are not
complete winning playthroughs or a percentage of all EUD functionality.

Import the ZIP normally and select Use Map Settings. Personal Wall Defense VT5
needs Modern timing. Classic/Modern remains an explicit lobby choice remembered
per map; there is no hidden timing autodetection.

## Installation and compatibility

Use test101 on every multiplayer device. Android/simulation/replay/Nearby build
is 101, room protocol 74 and save schema 14. The APK retains the existing signing
identity and supports ARM64 and x86-64 on Android 8.0+. Older saved-game schemas
migrate, including genuine test100 ordinary/Classic/Modern snapshots. New state
is validated before replacing the live world.

Replay playback retains the exact-engine policy. Test101 plays test101
recordings; older recordings require their matching engine. Cross-engine
simulation equivalence is not assumed.

Final validation includes focused native behaviors, retained UMS/campaign/input/
network/animation checks, genuine older saves, clean native-source reconstruction,
both Android ABIs, JNI exports, signing, package contents and 16 KiB alignment.
The exact current receipts are indexed by `validation/ums-release101.json`.
Historical receipts retain their original labels.

No physical Android, two-phone radio test, complete playthrough or Gradle lint
was performed.

## Remaining boundaries

Unknown memory, native callbacks, Windows x86 code and DLL execution remain
unsupported. GitHub compilers help produce reproducible programs; they do not
replace the engine compatibility runtime. Sight above 11, full capture-the-flag
lifecycle, automatic path-graph regeneration after terrain graphics edits and
some animation combinations remain gaps.

The new maps continue to expose further features. Bounce Ball advances through
its SCMLoader archive operation and then reaches a real resource-dialog pointer
and HUD-position write. 336 Bound advances through chat state and then writes
an entire structural unit-status word, including cloak/detection flags. Neither
operation is treated as a harmless no-op. The profile reports and [remaining-gap diagnosis](EUD_NEXT_GAPS101.md) retain
the exact latest failures, including later boundaries reached by the three new maps.

The chat bridge currently models closed, solo and network-all-recipient modes;
it does not invent ally/private-recipient editors. Virtual session/time views
are documented portable models rather than a complete Windows/Storm emulator.
