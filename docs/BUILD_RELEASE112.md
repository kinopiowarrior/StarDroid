# Building and sealing test112

The immutable baseline is the exact delivered test111 source ZIP and APK.
All 3,337 historical test/validation files remain byte-identical, including
all test111 receipts. Historical `BUILD111.txt` describes stable Android build
88 and remains unchanged. Current build instructions are in this file and
`BUILD112.txt`.

| Identity | test112 value |
| --- | --- |
| Android version code | 112 |
| Replay/simulation engine | 112 |
| Nearby build | 112 |
| Room protocol | 81 |
| Portable save schema | 21 |
| Baseline source SHA-256 | `f6c43364b9be22561616c21080080e3ac085e259e234b0e0b5ca6ab0401a6373` |
| Baseline APK SHA-256 | `28e3833c25f345835c4bfb335ad3fc1405f72de9c0a2f55a0f3b70b67f4a1bf4` |
| Existing certificate SHA-256 | `40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e` |

Schema21 records the selected melee CPU policy, town requests, regional AI
state and live EUD presentation bindings. `tests/export_migration112.py`
compiles its exporter against the unchanged delivered111 runtime and verifies
that baseline against the exact source archive. Its five real schema20 saves
cover ordinary UMS, Classic/Modern EUD, an active authored ordinary Center View,
and Hard melee. The candidate does not manufacture old saves by lowering its
serializer version. `tests/run_eud_migration112.py` imports these inputs into
dirty candidate state, verifies migration, and compares repeated-import and
schema21 continuation within the current engine.

The exact current gate list belongs to `tests/release_plan112.json`. Only
those reports represent current validation. Static reference evidence,
historical corpus results, host execution and physical-device testing remain
distinct claims. No complete legacy-save matrix or full community-map winning
playthrough matrix is implied.

The release sequence is:

1. Finish production changes and freeze sources plus the exact release plan.
2. Run the listed current feature and retained-regression gates. Bind each
   receipt to its actual source, inputs and executed binary where applicable.
3. Run `python3 scripts/verify_reproduction112.py`. It rebuilds the pinned
   upstream archive plus the ordered patch stack in an isolated temporary tree,
   comparing every prepared engine file and generated wrapper with production.
4. Rebuild ARM64 and x86-64 native libraries, Android resources, Java and D8
   from the frozen sources. Native compiles share the external compile lock.
   An unsigned stage may overlap runtime tests; reuse requires unchanged
   source, libraries, unsigned APK and build logs. Sign only after every
   required current report and reconstruction hash is validated again.
5. Verify the actual APK manifest, original certificate, both ABIs and 16 KiB
   alignment. Record `validation/android-build112.json`.
6. Run `python3 scripts/seal_release112.py`, then
   `python3 scripts/package_test112.py --check-only` and
   `python3 scripts/package_test112.py`.
7. Run `python3 scripts/verify_artifacts112.py`. This verifies actual compressed
   source bytes, preserves historical evidence, reconstructs the delivered
   native tree and compares all signed Android inputs and native libraries.

The existing `StarDroid-EUD-community-maps111.zip` is retained byte-for-byte
(SHA-256 `00876ef47c5b7ed83110d3080ae7d32090b6aaa75193e84a775f0d69e6249a56`).
It contains 32 unchanged originals and zero generated test maps. This release
does not promote its historical gameplay evidence to fresh test112 coverage.

Private signing material, caller-owned game archives/executables, toolchains,
temporary captures and caches stay outside the deliverable source and APK.
Fixture generators are source; generated map/save payloads remain test inputs
outside the deliverable source.
