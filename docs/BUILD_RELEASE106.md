# Building and sealing test106

This guide documents the build and verification process for test106. The
starting point is the exact delivered test105 source archive. Its 106-map pack contains
28 original maps and 78 authored regression fixtures. Every retained map must
remain byte-identical; the newly supplied Single Dark Defense file is already
one of those originals.

Android, replay and Nearby build identifiers are 106. Room protocol 76 rejects
older simulation peers during the HELLO exchange.
Save schema18 is retained. The valid-old-save gate covers twelve genuine
schema15–18 saves. The native text gate separately verifies atomic rejection
of affected collapsed-string saves. All devices in a multiplayer session must run the same app build.

The final release sequence is:

1. Finish production changes and declare a source freeze.
2. Use `tests/release_plan106.json` for the eleven required current-build
   reports, targeted original-map evidence, positive fixture and remaining limits.
3. Rebuild the relevant native, Java and retained regression tests against that
   freeze. Record the complete compiled source closure and exact original
   inputs. Historical test105 reports do not become test106 evidence.
4. Run `python3 scripts/verify_reproduction106.py`. This reconstructs the pinned
   upstream archive and ordered patches in an isolated temporary tree and
   compares every prepared file and generated wrapper without rewriting the
   frozen production tree.
5. Rebuild ARM64 and x86_64 native libraries, then run the real Android resource,
   Java and D8 packaging steps. Keep the candidate unsigned while gates remain
   incomplete. Use the existing private signing certificate only after all
   required receipts match the current source and inputs.
6. Finalize the release notes and checklist from the actual receipts, then run
   `python3 scripts/seal_release106.py`,
   `python3 scripts/package_test106.py --check-only`, and
   `python3 scripts/package_test106.py`.
7. Check the actual delivered source ZIP by reconstructing its engine in a new
   temporary directory; verify all source snapshot hashes, map checksums,
   retained-map bytes and APK signature/library hashes before delivery.

The release scripts pin the delivered test105 APK, source ZIP and map ZIP.
They require fresh test106 evidence, both Android ABIs and matching signing
certificate, exact required-report inventories, source stability, and an
explicitly targeted validation scope. The full test105 corpus matrix remains
historical. A diagnostic pass retains its separate map-compatibility outcome.
Sealing rejects draft plans, incomplete gates and changed receipt inputs.

SDKs, original game archives, original executable files, private signing keys,
temporary native binaries and external map inputs stay outside the source
deliverable. No physical-device or full map-playthrough result is implied by
host tests or by successful APK compilation.
