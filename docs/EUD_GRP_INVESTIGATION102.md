# Original-map GRP blockers found during test102

These are isolated diagnostic runs of the supplied, unmodified maps. They identify the next missing behavior; they are not passing gameplay profiles. Instrumentation exists only in `work/repulse102/trace2-snapshot`, outside production. `validation/eud-grp-investigation102.json` records the exact source snapshot, map, binary, log, heap dump, and primary-source hashes.

## Binggeul Turret Defense 1.5.5

The new mutable repulsion allocation lets the startup clear finish, including the formerly rejected final DWORD. The next failure is a persistent GRP edit outside the admitted frame-header bytes:

| Field | Observed value |
|---|---|
| GRP | `grpwire.grp`, kind 1 |
| Virtual DWORD | `0x7110041C` |
| DWORD offset | 1052 |
| Frame-table end / first changed pixel-data byte | 1054 |
| Original DWORD | `0x00400000` |
| Written DWORD | `0x00040000` |
| Failure | `invalid wireframe GRP saved immutable bytes` |

The changed pixel-data byte remains at validation time; it is not restored within the completed player pass. The current adapter only admits persistent frame-header edits. A future general GRP adapter would need to retain mutable pixel/line data, decode from that backing, invalidate the appropriate caches, and validate bounded save/restore state. Discarding the changed byte would not implement the authored behavior.

## Universe v2.053

The apparent invalid Wait is preceded by a specific graphics-layout detector:

1. Node `0x1A1B3648` tests the DWORD at `wirefram.grp + 12` (`0x7100000C`) for zero. The imported 32-bit asset returns `0x02070000`, so the condition fails.
2. The true path would reach node `0x1A4F8828`, the sole static setter of mask `0x8` in the shared flag word at `0x192AEB70`.
3. Near the end of the startup pass, node `0x1A1D9B04` checks that bit. It sees `0x00000200`, with bit `0x8` clear, and retains the next pointer to the crash path.
4. Node `0x193019F4` sets CurrentPlayer to `0xFFFF1571` and executes Wait with raw duration `0x80000000`. The engine rejects the invalid player context.

The pinned [eudplib wireframe implementation](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py) uses that same `wirefram + 12 == 0` check to set `is64bit`, exposed as `Is64BitWireframe()`. Its initializer then selects different 32-bit or 64-bit wireframe tables and copy logic. The exact source was retrieved and checked against Git blob `7077696c45bad3a446c8d3354965faef7516df8f`; SHA256 `251875cab643c6e396eb72afd79783613f97ca77c7a065be7a460d73d1df00b6`.

The evidence therefore points to an authored 64-bit-wireframe/client guard, rather than an ordinary delay that merely needs accepting. That is an inference: the original map's authoring source is unavailable. The current 32-bit asset value must not be fabricated as zero merely to pass the guard, because the selected layout changes subsequent behavior.

Static inspection of the supplied 1.16.1 executable shows the indexed Wait state writes at `0x004892F0` and `0x004892F7`. With this raw CurrentPlayer, 32-bit arithmetic reaches flag byte `0x00641F29` and timer DWORD `0x00615F44`. The latter overlaps CUnit slot 1477's sprite pointer at offset `0x0C`. Treating that Wait as a harmless yield or no-op would hide authored memory corruption and leave the failed guard unresolved.

Test102 keeps the operation unsupported. No trigger bytes, original-map names/hashes, layout-detector results, or Wait semantics were special-cased.
