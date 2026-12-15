# Bounded 1.16.1 data probes

Historical euddraft freeze code uses `EUDLoopList(tbegin, tend)`. That iterator
first dereferences its supplied header. With the preserved trigger layout, the
first dereference reaches the original trigger's previous link: a Storm TSList
terminator. Freeze then treats `terminator + 2376` as a trigger flags field.

Those addresses are initialized neighboring data in classic Brood War 1.16.1,
not zero-filled trigger flags. Build 96 exposes exactly the eight independently
verified DWORDs required by that iterator:

| Player | Probe address | Value |
| --- | --- | --- |
| 1 | `0x0051ABCC` | `0x00480D50` |
| 2 | `0x0051ABD8` | `0x00000000` |
| 3 | `0x0051ABE4` | `0x53454D54` |
| 4 | `0x0051ABF0` | `0x0047E6D0` |
| 5 | `0x0051ABFC` | `0x000000C0` |
| 6 | `0x0051AC08` | `0x00000020` |
| 7 | `0x0051AC14` | `0x00000000` |
| 8 | `0x0051AC20` | `0x53534553` |

The first value belongs to the five-entry UI callback table at `0x0051ABC0`.
Static disassembly shows `0x00480E56` passing that table to `0x00418100`, whose
indexed read at `0x00418134` copies a callback into a UI control. The remaining
probes fall in adjacent initialized RTTI and UI data. The adapter exposes only
numeric values; it does not run those callbacks, copy executable code, or open
the surrounding address space.

The two zero-valued probes are the second words of RTTI descriptors at
`0x0051ABD4` and `0x0051AC10`. Their code references use the raw-name accessor
at `0x0040C5BF`, which returns the inline name at descriptor `+8` without
populating a demangled-name cache. They are verified initialized zero words,
not a fallback for unimplemented addresses.

The caller-owned reference executable has file version 1.16.1.1 and SHA-256
`ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
That complete checksum independently matches the 1.16.1.1 baseline documented
by [BW116InputFix's author](https://github.com/NiteKat/bw116inputfix/blob/6044b5e605026459ba28b4323cf95a8f4c166f52/README.md).
This is a developer checksum comparison, not a Blizzard signature claim.
The executable is not bundled, and no Windows binary was executed.
Run `python3 tests/inspect_retail_probes96.py /path/to/StarCraft.exe` to verify
the reference checksum, PE mapping and all eight file-backed words locally.

The existing restored-read shadow permits older readers to subtract and restore
bits temporarily. A lasting write still fails before the trigger owner's pass
ends or waits. No new mutable state or save field is introduced by these probes.

Primary historical sources:

- [Freeze's traversal and flags reads](https://github.com/phu54321/euddraft/blob/c1169e19c896b494c28436d148bf8a05fa2214a2/freeze/freeze.py).
- [Freeze's conditional trigger decryption](https://github.com/phu54321/euddraft/blob/c1169e19c896b494c28436d148bf8a05fa2214a2/freeze/trigcrypt.py).
- [The iterator's initial dereference](https://github.com/phu54321/eudplib/blob/8d23272a7105b75e0367bc4596536791f5686b3c/eudplib/eudlib/utilf/listloop.py).

`tests/run_eud_retail96.py` verifies exact values, destructive extraction,
restoration, neighboring-address rejection, persistent-write rejection and
save/replay behavior. Actual original-map results remain a separate report;
passing these probes alone is not a claim that Eevee completes or wins.
