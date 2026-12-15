# Building and sealing test108

Test108 starts from the exact delivered test107 source archive and map pack.
All 107 baseline maps (28 originals and 79 regression fixtures) remain
byte-identical. Two new positive CC0 status/command fixtures require their
current native receipts and bring the separate pack to 109 maps.

Android, replay and Nearby build identifiers are 108. Room77 rejects the previous
Room76 simulation because timer consumers, authored commands, sprite hit testing
and EUD state hashing changed. Save schema18 is retained: these timer fields
already existed in persistent unit state. Eighteen genuine older-save cases
include three actual delivered107 exports; state/continuation checks do not
require old protocol hashes to equal the new algorithm's hash.

The twelve required current reports are declared in `tests/release_plan108.json`:
status and static reference; commands; sprite hits and static reference; Sniper
safe controls and its separate failure diagnostic; protocol; genuine saves;
ordinary UMS; EUD popup; and admission detection. The complete test105 corpus
remains historical. Static spans and diagnostic success do not establish a
successful map playthrough. The invalid proposed undeclared nonempty GRP decoder
and its invented fixture were withdrawn before native freeze.

The release sequence is:

1. Finish production changes, declare a source freeze, and finalize the plan's
   exact targeted scope, positive fixture inventory and limitations.
2. Run the agreed current-source feature and retained regression gates. Bind
   actual source, inputs and binary paths; retain separate diagnostic labels.
3. Run `python3 scripts/verify_reproduction108.py` to reconstruct the pinned
   upstream source and ordered patches without changing production.
4. Rebuild both Android ABIs, resources, Java and D8. Sign only after every
   required report matches the frozen sources. Verify the delivered107 signing
   identity, exact payload/version, and 16 KiB alignment.
5. Finalize prose and checklist; run `python3 scripts/seal_release108.py`, then
   `python3 scripts/package_test108.py --check-only` and
   `python3 scripts/package_test108.py`.
6. Run `python3 scripts/verify_artifacts108.py` against the actual delivered ZIPs.
   Reconstruct the engine independently and verify all baseline maps and
   historical validation files remain unchanged.

The scripts reject draft plans, stale reports, source changes and invalid
payloads. SDKs, original game archives/executables, private signing material,
external map inputs and temporary captures stay outside source delivery. Host
checks do not establish physical Android or two-phone radio behavior.

All twelve current reports and isolated source reconstruction pass. The final
APK contains fresh ARM64 and x86-64 libraries, passes actual manifest108,
signature and 16 KiB alignment checks, and uses the delivered107 certificate.
The actual delivered source ZIP reconstructs all 485 engine files and two
wrappers exactly; all 107 old map bytes and 1,987 historical validation files
are preserved. The final pack contains 109 maps.
