# Remaining EUD behaviors found during test100

These are follow-up diagnoses, not additional supported features or passing
gameplay tests. Original maps remain unchanged in the separate map download.
The test100 runtime and its recorded source hashes were frozen before these
read-only investigations. Executable references were inspected, never run.

## Sniper Sanctuary II: dying-unit mutation

The observed failure is at `0x006124C8`, unit pool slot 1432 plus `0xA0`.
That DWORD contains build queue entry 4 and raw 8.8 energy. The first failing
operation subtracts bit 31 as part of a complete destructive memory reader.
Its linked trigger sequence restores the original DWORD at `0x191C78A0`.

The caller then adds `0x01900000` to its copied DWORD at `0x191B99C8` and
writes the changed value back to the same dying Ghost at `0x191D3348`.
This is a persistent energy change after the restored read. A temporary
read shadow alone cannot implement it. The captured owner/order word also
has a pending change from `0x00000007` to `0x00000307`; its final restoration
or intended lifecycle effect has not been established.

Further work needs evidenced dying-unit scalar and order semantics, with
identity, death processing and slot reuse handled correctly. Permitting all
writes or discarding the restoration check would conceal the missing behavior.
The bounded offline trace used an explicitly illustrative energy value because
the diagnostic snapshot omitted that native value; it was not a gameplay replay.

Original map SHA-256:
`30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f`.
Native CHK SHA-256:
`2dd48950c4922e286d8b512211eaa84fe082554cf60e3c8b9071744ab7ba7658`.

## Bounce Ball II: archive ordering

The immediate `0x30000000` failure is a restoring pointer reader at offset
zero of the port's virtual archive handle. The surrounding original trigger
program then moves the last archive to the beginning of a Storm-style doubly
linked archive list. It reads the tail through `0x1505ADFC`, follows its previous
link, changes the previous archive's next link and the global tail, then reads
the head through `0x1505AE00` and relinks the former tail before it.

This needs persistent, bounded archive-list and resource-order semantics.
Adding one immutable field would merely move the failure to the following
writes. The map algorithm and original trigger-byte matches are established;
exact retail resource-lookup priority remains unverified without the matching
Storm DLL. This is separate from the zlib/mixed-compression support added in
test100.

## 336 Bound: chat editing state

The original map has two direct `Exactly 0` conditions on `0x68C144`. They
gate Insert/Delete handlers that hide or show the map's description. No direct
authored writes were found; indirect or later self-modified writes are not
ruled out by that scan.

The inspected 1.16.1 field is a local chat UI byte: 0 closed, 1 offline open,
2 all recipients, 3 allied recipients, and 4 the existing recipient filter.
It changes when chat opens, submits, cancels or initializes. Test100 records
submitted chat text but does not yet record the editing-mode transitions.

A compatible extension needs ordered per-player input state, lifecycle resets,
save/hash/replay handling and trigger-owner reads consistent with keyboard
input. Returning zero would incorrectly permit hotkeys while typing. Reading
the current viewer's UI would make peers or replay viewpoints disagree. Modes
3 and 4 also require actual recipient behavior before claiming parity.

Original map SHA-256:
`b071f97ea820f762724c8b657a698c12e3c6f2a024fdbbdf0ecf4fee6a8112b0`.
Native CHK SHA-256:
`0c32453bb8ffc0ed36ce98769fc6df0dd4d953aa4574fa1dfb985d6256106441`.

Other remaining boundaries, including sight above 11, animation combinations,
CTF placement, terrain/path-graph separation, and unverified authored controls,
remain documented in [the build guide](UMS_TEST_BUILD100.md) and the exact
Classic/Modern corpus results. These diagnoses are not a percentage measure
of overall EUD implementation.
