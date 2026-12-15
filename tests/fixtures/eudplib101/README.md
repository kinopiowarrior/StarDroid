# Pinned producer reference

`jumptable.py` is the unchanged MIT-licensed upstream file from
[armoha/eudplib](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/ctrlstru/jumptable.py),
commit `979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf`.
Git blob: `b495222a904e75ceb3aee4871a354bcfe15ff2fe`.
SHA-256: `4eed43aceff08f18cfea4c136c72b5985a2c06c6133a2da8d71d41cc745a3aaa`.

The adjacent unchanged upstream MIT license has SHA-256
`b9c02a13f0866ff9472e811dee7e0b304b340c047359eeb324e035ac4536adaa`.
Copyright remains with upstream authors. This is a test-only reference; it is
not imported by the application or bundled into the APK.

`tests/create_eud_producer101.py` verifies the source hash, extracts only the
audited `EUDJumpBuffer.WritePayload` function AST, then invokes it with integer
target pointers and a bounded byte sink. Module imports, registration callbacks,
compiler build hooks and all other functions are never executed. No downloaded
executable or full eudplib installation is used.

The original surrounding scenes are CC0-1.0. They exercise 593-entry stride-4,
594-entry stride-8 and4096-entry stride-8 buffers. Native tests traverse every
entry, check live target changes and skip flags, then compare saved continuation
and exact replay. This tests generic trigger geometry emitted by a modern
compiler; it does not assert compatibility with every Remastered-specific
address or every construct emitted by that compiler.
