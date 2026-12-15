# Independent review of build 119

Reviewed the patch detector, independent native MPQ reader, catalog generation,
reference provenance, offline delta reconstruction, and final build/test receipts.
No remaining blocker was found within this scope. The recorded source hashes
match the final reviewed files.

The supplied archive independently produced the detail fingerprint
`b337d65cbb208eca848020cf246807b3ca323f0751f6a1fc91439ce5a943cbeb`.
Its correct displayed family is **1.15–1.16 (data match)**. The broader gameplay
fingerprint alone cannot distinguish it from several later releases. The UI
makes no exact Windows executable-version or whole-archive authenticity claim.

The catalog covers 29 classic release labels from 1.02 through 1.17.0 across
61 StarCraft/Brood War reference cases. Reconstructed probe fixtures have no
exact-archive fingerprint entry. Official delta records are now applied to bases
whose size and source CRC32 match; earlier identical-record comparisons remain
corroboration only. No installer executable was run. The original record header
has no target checksum; decoder correctness also uses separate known targets.

One review finding was corrected: a concurrent change to an MPQ launcher prefix
could make the general reader select an earlier, unvalidated header after
preflight. The reader now masks the prefix and freezes the accepted header.
A deterministic regression covers this case. Declared archive and packed-member
bounds are enforced. Probe failures do not modify the running game's archives
or error state. Full rehashing and existing UI request checks reject stale results.

Verified current evidence:

- Detector: 1,738 checks, 114 scenarios, 61 references, and nine UI languages.
- Native reader: 22 packing, encryption, bounds, malformed-input and race cases.
- Offline delta decoder: 36 hand-calculated/adversarial cases and 12 targets
  matching the independent full 1.02 archive byte for byte.
- Both Android ABIs contain the new JNI entry point. The signed APK matches its
  recorded native libraries, passes ZIP checks, and uses the previous release
  certificate. It contains neither the private signing material nor patch_rt.mpq.

Physical Android rendering, live device installation, every localized/custom
archive, Remastered CASC data, and full campaign/multiplayer regression testing
were not performed. The change does not alter simulation or protocol source.
See the current validation/*119.json receipts for exact inputs and limits.
