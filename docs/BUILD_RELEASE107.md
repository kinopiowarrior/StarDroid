# Building and sealing test107

Test107 starts from the exact delivered test106 source archive and map pack.
All 107 baseline maps (28 originals and 79 regression fixtures) must remain
byte-identical. New positive fixtures require a current passing native receipt.

Android, replay and Nearby build identifiers are 107. Room76 and save schema18
are retained because no native simulation correction is included. The six
current report gates pass, including fifteen genuine older-save cases with
three delivered106 upgrade fixtures. The final APK contains freshly built
ARM64 and x86-64 libraries, uses the delivered106 signing certificate, and
passes signature and 16 KiB alignment checks.

The final release sequence is:

1. Finish production changes and declare a source freeze.
2. Finalize `tests/release_plan107.json` with the required current-build reports,
   exact validation scope, positive new fixtures and remaining limitations.
3. Compile and run the relevant tests against that freeze. Record the compiled
   source closure and unchanged input hashes. Earlier reports remain historical.
4. Run `python3 scripts/verify_reproduction107.py`. This reconstructs the pinned
   upstream archive and ordered patches in a temporary tree and compares every
   prepared engine file and generated wrapper without changing production.
5. Rebuild ARM64 and x86-64 libraries, then run Android resource compilation,
   Javac and D8. Keep an unsigned candidate while required gates remain pending.
   Use the retained private signing certificate only after all gates match the
   final source. Verify signature, exact packaged libraries and 16 KiB alignment.
6. Finalize release prose and checklist, then run
   `python3 scripts/seal_release107.py`,
   `python3 scripts/package_test107.py --check-only`, and
   `python3 scripts/package_test107.py`.
7. Verify the actual source ZIP snapshot and reconstruct its engine in a separate
   directory. Check map checksums, unchanged baseline map bytes and APK receipts.

The release scripts pin the delivered test106 APK, source and map archives.
They reject historical reports presented as current107 evidence, draft plans,
source changes, incomplete receipts and invalid payloads. The complete test105
corpus matrix remains historical. A passing diagnostic retains its separate
map-compatibility result.

SDKs, original game archives/executables, private signing material, external maps
and temporary outputs remain outside the source deliverable. Host checks do not
establish physical Android controls, two-phone radio behavior or full map wins.
