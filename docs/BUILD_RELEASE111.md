# Building and sealing test111

The immutable baseline is the exact delivered test110 source, APK, and
132-map archive. The release retains all prior source files and historical
test/validation bytes. Historical `BUILD111.txt` describes the older stable
Android build 88 and is intentionally unchanged.

Android, replay, and Nearby simulation identifiers are 111. Room protocol 80
rejects older simulation builds. Save schema 20 adds AI thread termination, generic AI patrol targets, and
blocking Center View state; the current migration gate uses genuine schema-19 saves
created by unchanged test110 code.

The current gates are explicitly listed in `tests/release_plan111.json`.
Only those reports count as freshly validated. Full community-map wins,
physical Android controls, two-phone radio behavior, and the complete earlier
corpus matrix are not implied by the targeted checks.

The release sequence is:

1. Finish production changes and freeze the source and exact release plan.
2. Run its current feature and retained regression gates. Each report binds
   actual source, inputs, and the executed binary where applicable.
3. Run `python3 scripts/verify_reproduction111.py`. It independently
   reconstructs the vendored engine and ordered patches without replacing the
   production tree.
4. Rebuild ARM64 and x86-64 native libraries. Compile Android resources and
   Java/D8 from the frozen sources. Sign with the established release key only
   after all required gate hashes still match.
   Unsigned compilation may overlap long runtime tests. Reuse that stage only
   when every production input, native library, unsigned APK, and build-log
   hash still matches; all current gates and reconstruction must pass before
   signing. A changed source requires a new unsigned build.
5. Verify the actual manifest, both ABIs, original signing certificate, and
   16 KiB alignment. Record `validation/android-build111.json`.
6. Run `python3 scripts/seal_release111.py`, then
   `python3 scripts/package_test111.py --check-only` and
   `python3 scripts/package_test111.py`.
7. Run `python3 scripts/verify_artifacts111.py`. It reconstructs the engine
   from the actual delivered source ZIP and compares the Android build inputs.

The separate community download contains unchanged original gameplay maps,
with their actual evidence and limits. It excludes generated regression maps
and maps with unresolved failures. The previous 132-map testing archive stays
available as historical test material; test111 does not silently replace it.

Private signing material, caller-owned game data, game executables, toolchains,
temporary captures, and build caches are excluded from the source and APK.
Fixture generators remain source; generated test-map payloads are not included
in the community download.
