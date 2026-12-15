# StarDroid 1.6.3

Android version code: **129**.

- Fixed “Archive staging paths cannot contain links” when Android exposes the app’s private cache through a directory alias. This affected RAR imports, including Remastered installation archives.
- The shared importer now resolves the trusted app cache directory before creating its private staging folder. Links inside an archive or staging folder are still rejected; archive integrity, size limits, cancellation and cleanup checks remain in place.
- Existing RAR/ZIP support, imported content, graphics, gameplay, saves and settings are retained. All six native libraries are byte-identical to the delivered 1.6.2 APK.

Install this APK over 1.6.2, then retry the same import. This staging-path error does not require repacking the archive. Do not uninstall first.

Validation compares the old and fixed importers against the same native decoder, repeats the affected import suites and checks the signed Android package. The complete Remastered import uses the actual 54-part input through aliased private directories. These are host and build checks; physical-device behavior remains unverified.
