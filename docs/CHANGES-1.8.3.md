# StarDroid 1.8.3

Fix oversized Remastered archive imports and incomplete box selections.

- The game-data importer recognizes complete Remastered installations inside ZIP and RAR archives, including multipart RAR sets. Selecting an installation through the original-files picker no longer sends it through the smaller 4 GiB archive limit.
- Installation archives retain the existing 32 GiB compressed and expanded limits, per-file limits, free-space checks, integrity checks and transactional installation. Validated files pass to the installation importer without extracting the same archive twice.
- Original MPQ files and campaign bundles retain their content limits. Existing working data is kept when an installation import fails.
- Box selection applies the 12-unit cap after eligibility filtering. A building, enemy or stale selection no longer takes a slot away from an eligible unit later in the box. The fix uses the shared selection path for Classic, Remastered and Carbot graphics.

## Patch data

A fresh import of a complete Remastered installation creates `STARDAT.MPQ`, `BROODAT.MPQ` and a compatible `patch_rt.mpq` from its effective Classic assets. A separate legacy patch download is not required. This is not a download of the latest patch and does not imply a particular legacy patch version.

An existing complete Classic installation and its patch remain intact. Explicitly importing a legacy `patch_rt.mpq`, directly or inside ZIP/RAR, transactionally replaces the active patch.

## Updating

Install over the existing app without uninstalling or clearing data. Retry the archive import with `Data` and its matching `.build.info` together; select all parts for a multipart RAR.

The 1.8.2 campaign portraits, Classic-content conversion and cinematics remain included. Saves and multiplayer/replay formats are unchanged.

Validation records distinguish host regression checks from device testing. This update was not exercised on a physical Android device.
