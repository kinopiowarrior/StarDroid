# Game-data patch display (test118)

App Options shows **Game-data patch** immediately below the StarDroid app version.
It identifies the actual active `mpq/patch_rt.mpq`, separately from the app version
and the native engine's emulation target. No executable is imported or executed.

| Active patch data | Display |
| --- | --- |
| Either recognized exact archive below | 1.16.1-compatible |
| Other, modified, localized or unrecognized archive | Unknown |
| No active patch file | No patch file |
| Selected storage unavailable or read failed | Unavailable |
| Import or storage move in progress | Updating… |
| Background identification running | Checking… |
| Archive identity/size/time changes during reading | Files changed; reopen options |

The row identifies patch **data compatibility**, not an installed Windows
executable's precise patch revision. Releases can share data, and an MPQ alone
does not prove the executable version. This also does not claim that StarDat,
BrooDat and campaign files are all from one matching release/language. An unknown
or mixed set never gets a guessed exact executable version. Existing imports and
gameplay are unchanged; an unknown label does not reject otherwise accepted data.

## Fingerprint evidence

The exact fingerprints and decoded-member hashes are in
[`tests/patch-version118-reference.json`](../tests/patch-version118-reference.json).

| Archive | Bytes | SHA-256 |
| --- | ---: | --- |
| Supplied baseline patch | 984479 | `0cdf6b90bb4aecdbada88fed031933c7650ef54493d0a4b9fa25bf0ccdde5dcc` |
| Independent original patch | 1133908 | `7cd5f830ee0d97d2039885b71ad6bf84b10faba0a53cb8c6b7d565591f4615dc` |

The independent archive is the **original/** file in
[chenyur/patch_rt.SC2](https://github.com/chenyur/patch_rt.SC2/tree/master/original),
not the repository's modified root archive. Its author's
[README](https://github.com/chenyur/patch_rt.SC2/blob/master/README.md) identifies it
as “Original patch_rt.mpq from Broodwar 1.16.1”. This is primary author provenance,
not an official Blizzard signature. The receipt pins both Git blob IDs, the
README hash and full archive hashes.

The supplied archive has a different container layout/listfile. The eight
decoded members checked independently are identical: units, weapons, flingy,
technology and upgrade data; AI and image scripts; and the main text table.
This supports the bounded **1.16.1-compatible** data label. Neither an old test
directory name, the filename, file size/date, an adjacent uploaded executable,
nor the engine's 1.16.1 memory layout is used as version evidence. No claim of
complete archive member equivalence is made. Additional fingerprints need their
own evidence before being added; arbitrary language/mod archives stay Unknown.

## Refresh and validation

The approximately 1 MB known patches are hashed on the existing I/O executor on
every opening of App Options. There is no persistent fingerprint cache and no
size/mtime shortcut, so replacing an archive with different same-size bytes also
refreshes correctly. Files larger than 512 MiB are bounded as Unknown. UI updates
are discarded after view/request replacement, leaving options, activity
destruction, an import, unavailable storage or active storage change. Existing
import/storage completion and language selection rebuild the options view.

`tests/run_patch_version118.py` runs the production detector and the exact
Activity presenter method with host Android primitives. It covers both real
known inputs, unknown/missing/inaccessible data, same-size/same-mtime mutation,
reimport, active storage replacement, background/UI ordering, lifecycle guards
and all nine interface languages. It freshly compiles the existing MPQ reader
and repeats the eight decoded-member comparisons. The report binds source,
generated adapter, input, compiler and binary hashes in
`validation/patch-version118.json`.

This targeted gate does not claim a physical Android-device session or prove a
whole imported installation is internally matched. Full application compilation
is recorded separately in the build118 release validation.
