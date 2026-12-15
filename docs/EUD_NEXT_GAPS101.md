# Remaining original-map gaps in test101

The final freeze1 binary tested the unchanged originals under both explicit
Classic and Modern timing profiles. The first failures below are reproducible
startup boundaries, not completed playthrough results. No original map bytes,
compiled payloads or authored triggers were patched to pass them. The full
matrix and preserved test100 modes are documented separately in
[EUD_CORPUS_RESULTS101.md](EUD_CORPUS_RESULTS101.md) and
[EUD_CORPUS_RESULTS_MODERN101.md](EUD_CORPUS_RESULTS_MODERN101.md).

| Original | Profile | First remaining failure | Frame | Trigger |
|---|---|---|---:|---|
| EUD Sniper Sanctuary II | Classic and Modern | Persistent write to read-only data at `0x005DA404` | 2 | `0x191DECF4` |
| EUD Bounce Ball II 0.8 | Classic and Modern | Memory read at `0x0068C234` | 2 | `0x1087F320` |
| 336 Bound 1.01 | Classic and Modern | Memory write at `0x0061B024` | 4 | `0x193571A8` |
| Binggeul Turret Defense 1.5.5 | Classic and Modern | Memory write at `0x76007238` | 2 | `0x19997474` |
| Random Ability Computer Universe v2.053 | Classic and Modern | Action player context `0xFFFF1571` | 2 | `0x193019F4` |
| Random Hero Defense | Classic | Literal null memory read | 2 | `0x19A8CC28` |
| Random Hero Defense | Modern | Memory write at `0x00513B68` | 2 | `0x195ECD5C` |

Sniper advances past its earlier pending-death fields and palette initialization.
The remaining address is slot749, CUnit+0x4C. The final dump contains an allocated
Ghost owned by P8, with a sprite and Die order/state0; its native packed word is
`0x00000007`, while an uncommitted read shadow contains `0x00000307`.
This is precise remaining state evidence. It does not establish that this unit
still has every native list membership required by the supported pre-cleanup
order replacement. Test101 rejects the unresolved persistent write.

336 Bound advances past the ordered chat-state input read. It then writes the
complete status DWORD of live Zergling slot1538 from `0x00170001` to
`0x00A00900`. The new value includes cloak/detection flags and clears other
native status bits. Supporting this requires coherent native list, visibility
and lifecycle behavior; partially applying the requested word is not supported.

Binggeul advances through raw weapon-byte staging and the live air-repulsion
pointer. Its next write is at the final partial DWORD of the proven 171 by171
byte grid: `0x7238` is the last byte of the 29,241-byte allocation, while the next
three bytes lie outside that allocation. This is also a write to the projected
grid, whose supported operations are reads and fully restored destructive
readers. Accepting arbitrary clearing would require real mutable grid semantics,
not only accepting tail padding. The final corpus retains this exact rejection.

Universe advances through secondary-order storage and raw orders.dat fields.
Its next failure is the authored action-player context shown in the table.
The current-player value is `0xFFFF1571`; the node first installs that value and
then contains a Wait action with raw duration `0x80000000`. This documents the
observed context boundary without assigning an unverified high-level purpose.

Random Hero Modern advances through both minimap and unit-palette initialization.
The next write at `0x00513B68` remains unsupported. Classic still reaches the
original literal-null read. Only profile-dependent branch behavior has been
observed for this new map; the older tower-map timing diagnosis is not used as
proof of Random Hero's guard purpose.

Bounce's unknown address remains a separate boundary after its archive-search
operations. No zero value is invented for it.

The raw final startup evidence is retained in `work/maps101/final-classic` and
`work/maps101/final-modern`, with per-run original, binary and log hashes. Final
corpus aggregation copies logs and failure-state dumps into the corresponding
`validation/eud-corpus101` and `validation/eud-corpus-modern101` directories.
Development snapshot2 evidence in `work/maps101/development-probes2/results.json`
records earlier blockers and advancement only; it is not final compatibility
acceptance.

A generic movement assertion is a separate kind of incomplete evidence. In
particular, Futbol's authored controls have not been demonstrated by that
harness. Such a failed bounded profile does not alone prove that the map is
broken. Full wins, all custom UI operations, physical Android play and two-phone
transport are not claimed by the corpus.

## Read-only triage for the next cycle

These additional findings use the final dumps and static inspection of the
pinned 1.16.1 executable (SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`).
They do not change test101 compatibility or its validation results. No original
executable was run and no map or harness was changed for this inspection.

**Random Hero Modern: scroll-step table.** `0x513B68` is the seven-by-seven
byte mouse/keyboard scroll-speed table, independently identified by the pinned
[EUD book entry](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/MouseandKeyboardScrollSpeed.md).
Retail instructions at `0x47F205/0x47F208` index it as `setting*7+step`;
`0x47F210`, `0x47F226`, `0x47F247` and `0x47F25B` pass the selected byte to
the four camera-scroll routines. The final payload's first action at
`0x195ECD5C` writes zero to its first DWORD. The pinned initial bytes there
are `00 00 08 08`. This identifies a presentation/input adapter, not a new
game-speed setting. A future implementation must preserve the 49 authored
bytes and connect them to actual scrolling, with local camera input kept out
of synchronized simulation state. The reason Classic takes its null-read
branch remains unresolved.

**Universe: Wait has out-of-range indexed memory effects.** The pinned retail
Wait handler at `0x4C5250` loads CurrentPlayer from `0x6509B0`, checks a byte
at `0x6509B8+CurrentPlayer`, and, on the eligible first-execution branch,
writes the raw duration DWORD to `0x650980+4*CurrentPlayer` before setting
that byte. Witnesses are `0x4C5251`, `0x4C5257`, `0x4C5284`, `0x4C5287`
and `0x4C528E`. The final payload contains SetCurrentPlayer(`0xFFFF1571`)
followed by Wait(`0x80000000`). Under retail 32-bit arithmetic, those indexed
addresses become `0x00641F29` and `0x00615F44`; the latter coincides with
CUnit slot1477's sprite-pointer DWORD (`+0x0C`). Thus clamping the value to an
ordinary player or ignoring the Wait would not reproduce the observed program.
Whether this branch is intended gameplay, a guard failure, or deliberate
invalid-pointer behavior remains unresolved. The next investigation should
trace its preceding conditions and wait-flag value before attempting any
bounded virtual equivalent of those side effects.

**Sniper: distinguish detachment from an unfinished shadow transition.**
The final pool dump establishes the Ghost's fields but does not enumerate its
world/player list membership. Its ordinary `unit` rows deliberately exclude
all dying units, so absence from those rows cannot prove detachment. There is
also a separate candidate cause in the current dispatcher: a dying CUnit's
`+0x4C` write may use the native pending-death path only while no read shadow
already exists. Once an earlier destructive write creates a shadow, subsequent
writes remain there until they restore the original DWORD. A final `0x307`
changes the order byte to PlayerGuard while restoring owner7, rather than
restoring the original `0x7`. The existing dump cannot determine which path
created it. Next-cycle tracing should capture the first shadow-producing
action, subsequent writes, and both list memberships before considering an
atomic commit of a fully validated final order word. Removing the death/list
checks alone is not supported by this evidence.
