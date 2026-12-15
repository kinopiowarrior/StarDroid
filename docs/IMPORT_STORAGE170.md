# Import staging and storage failures (1.8.28 / build 170)

The reported message, `Cannot create a RAR output folder.`, came from
`mkdirat` inside an already-open extraction directory. It did not identify
the OS error, so the screenshot alone cannot distinguish a deleted staging
folder, exhausted storage/quota, or a permissions failure. The exact reported
RAR and phone were not available for this investigation.

## Reproduced failure and fix

All five app archive routes previously staged the compressed archive and its
expanded files in `getCacheDir()`. Android documents that it may remove cache
files to reclaim storage. Large installation imports must not depend on those
files staying available throughout extraction and transactional installation.

The exact delivered build-169 extractor reproduces the screenshot's message
when its open output directory is deleted before it creates a nested folder.
The open directory descriptor remains valid, but `mkdirat` returns `ENOENT`.
The old Java free-space check also treated zero usable space as an unknown
value and continued after a staging directory disappeared.

Build 170 routes installation, content, map and replay archive work through
app-private `getNoBackupFilesDir()/archive-work`. These are required temporary
files, outside Android's disposable cache and excluded from backup. Existing
archive transactions still own unique stages and remove them on success,
failure, cancellation, and close. Stale stages are removed on first use.
Abandoned stages from the former cache location are cleaned on the existing
I/O worker, without blocking startup or deleting active imports or unrelated
files.

The free-space guard now rejects zero usable space and missing work folders.
Native failures preserve the operation, captured `errno`, bounded escaped
relative path, and available MiB where measurable. Space exhaustion, quota,
permissions, read-only storage and a vanished folder receive distinct advice.
Diagnostic paths remain ASCII for the existing JNI exception boundary, even
when an archive name contains supplementary Unicode characters.

No imported files are executed. CRC checks, dictionary/entry/size limits,
exclusive output creation, descriptor-relative directory traversal, link
rejection, and transactional installation remain in place. The change does
not make insufficient storage sufficient; it prevents active work from being
classified as disposable cache and makes remaining failures actionable.

## Verification

`tests/run_import_storage170.py` uses the exact build-169 source ZIP and the
existing redistributable synthetic RAR fixtures. Its final run passed:

- 12 native cases, including the old exact error reproduction, fresh nested
  output, directory reuse, deletion/replacement races, symlink rejection,
  bounded Unicode diagnostics, and injected storage/quota/permission failures.
- 33 Java checks with the real JNI RAR decoder and `-Xcheck:jni`: a fresh
  protected staging tree survives deletion of the separate cache during
  extraction; active/stale/legacy cleanup, failure cleanup, and zero/missing/
  low-space boundaries are checked.
- All 64 existing native RAR regression cases, including payload hashes,
  RAR4/RAR5, solid/multipart/selected extraction, corruption, limits and paths.
- All 211 checks across 60 existing Java archive cases, including ZIP/ZIP64,
  grouping, cancellation, provider errors and stage cleanup.

Current receipts are `validation/import-storage170.json`,
`validation/native-rar-regression170.json`, and
`validation/archive-imports170.json`. Historical reports are unchanged. Source
hashes were stable throughout the run. No physical Android/provider test or
successful import of the unavailable user archive is claimed. Cache eviction
is a verified failure mode, not proof of the unique cause on that phone.

Android reference: https://developer.android.com/training/data-storage/app-specific
