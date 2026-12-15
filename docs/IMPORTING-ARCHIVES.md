# Import ZIP and RAR archives

StarDroid accepts ZIP and RAR archives in every content importer.

| Content | Import screen |
| --- | --- |
| Core MPQs, campaign, music, story and cinematic packs | App Options → Import game files |
| Maps (`.scm`, `.scx`) | Custom game or host map selector → Import |
| Replays (`.rep`) | Replay browser → Import |
| Complete Remastered installations and graphics packs | App Options → Import game files → Files or archives |

The same **Files or archives** choice accepts individual original game files and detects archive contents. For an unpacked Remastered installation, choose **Installation folder** instead.

## Split RAR files

Select **all parts at once** in Android's file picker. Long-press a file to start selecting several, or use **Select all** if your file picker provides it. Selection order does not matter.

Both modern `Data.part01.rar`, `Data.part02.rar`… and legacy `Data.rar`, `Data.r00`, `Data.r01`… names are supported. Keep their original names and do not mix different archive sets. An absent or damaged part produces an error instead of installing incomplete extracted content.

For Remastered installation data, include `Data` and `.build.info`. If the RAR contains only `Data`, select the matching `.build.info` alongside all RAR parts. See [Remastered graphics](REMASTERED-GRAPHICS.md).

## Supported archives

- RAR4 and RAR5, including solid archives and split volumes.
- Stored or deflated ZIP and ZIP64 archives.
- Nested folders inside an archive, with the usual content-specific validation.

Password-protected archives, self-extracting RAR executables, links, special files and unsafe or conflicting paths are rejected. A RAR dictionary above 256 MiB is also rejected; recreate that archive with a smaller dictionary or extract it first. This does not affect the original StarCraft `Install.exe` MPQ importer.

## Space and failed imports

Keep the app open and leave enough free internal storage for the compressed archive and extracted files. Importing a large archive from an SD card still uses temporary internal storage. Split volumes are copied once; the app does not make an intermediate full ZIP.

The app checks archive integrity before passing extracted content to the relevant importer. Remastered graphics retain the previous selected pack if import fails. Game-data replacement uses a recoverable transaction. Map and replay imports report failures and retain valid independent imports; existing content with the same hash is reused.

The Remastered importer has progress and cancellation controls. All importers report completion or errors and clear their temporary files. Archives exceeding their content-specific size or file-count limits are rejected.
