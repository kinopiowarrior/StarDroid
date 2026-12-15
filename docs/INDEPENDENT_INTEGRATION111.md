# Independent integration review — test111

The actual signed APK, community archive and candidate source ZIP passed an independent read-only review. No release-blocking discrepancy remained. This note is added before the final source packaging pass; the final source ZIP hash belongs in the separate `artifact-validation111.json` and `SHA256SUMS111.txt`, avoiding a self-referential hash inside the archive.

## Actual artifacts and provenance

- APK SHA256: `28e3833c25f345835c4bfb335ad3fc1405f72de9c0a2f55a0f3b70b67f4a1bf4`.
- Community ZIP SHA256: `00876ef47c5b7ed83110d3080ae7d32090b6aaa75193e84a775f0d69e6249a56`.
- `apksigner verify` independently passed v2/v3 verification. The certificate SHA256 is `40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e`, matching the unchanged delivered test110 APK.
- The actual manifest identifies `org.openbw.androidtest`, version1.1.1/build111, minimum API26 and target API35. Both ARM64 and x86-64 are present. All four packaged native libraries exactly match the source archive's libraries and the signed build receipt. Their ELF architecture and load-segment alignment were checked; APK 16 KiB alignment also passed.

The archive review checked CRCs, unique safe entry names, every source snapshot hash and all unchanged baseline files. All 3,268 prior test/validation files remain byte-identical, with no baseline source removals. No private signing files, caller MPQs or Windows executables were present. The current README correctly identifies test111 and distinguishes the older stable-release links.

A separate temporary extraction of the actual source ZIP successfully ran its own `scripts/prepare_native.py`. All 488 reconstructed engine files and both generated wrappers matched the shipped reconstruction receipt. Every Android build source hash matched that extracted/reconstructed tree. The final packaging step must rerun `scripts/verify_artifacts111.py` after adding this note.

## Gates and claims

All 20 explicitly named feature, UI, static-reference, migration and package gates were passed and bound to the signing receipt. The release also binds isolated source reproduction and the Android build. Static instruction witnesses, handler inventories, host Java checks and native gameplay tests remain distinct kinds of evidence; they are not interchangeable map-playthrough claims.

The review confirmed the following important boundaries:

- Poker's unchanged original has five standard Banner buttons and enabled Mind Control in the bottom-middle position, with working target mode. Its five Reavers and first-card exchange also pass omitted-input, save and replay controls. Real Mind Control ownership transfer is separately exercised in CC0 fixtures. A human-player ban inside Poker SOLO is unverified.
- Cinematic input passes the actual native Escape handler, authored lock/unlock, shared-wait isolation, queued-input saves, active skip-flag continuation, replay and APM checks. The Java gate compiles production dialogue presentation and the verbatim Back method. EUD-VM skipping and built-in expansion-campaign skipping are excluded; the latter matches the verified retail guard.
- Center View is a deterministic ordinary solo UMS implementation. Stock AI patrol is a documented native Patrol adaptation. Original AI region/attack/scouting parity and the remaining unsupported instructions are not declared complete.
- Save schema20 and simulation build111 are explicit. Genuine test110/schema19 migration is a separate current gate; older replay/network versions remain gated.

The community ZIP contains exactly 32 unchanged original maps, zero regression fixtures and four documented exclusions. Every map matches its baseline original bytes and is absent from the 96 baseline regression-fixture hashes. Per-map evidence receipts and the archive checksum inventory match. Required Modern timing and Universe's 64-bit wireframes are visible in its README. Historical map evidence retains its original build; only the named current checks are freshly validated.

Full UMS equivalence, universal EUD support, complete winning playthroughs, physical Android input and two-phone radio behavior are not established by this release's host tests. The release plan, checklist and package documentation consistently retain these limits.
