# Game-data patch detection 119

Build 119 recognizes classic patch-data families from 1.02 through 1.17.0,
including standalone StarCraft and Brood War. The reference corpus contains
29 release labels and 61 reference cases. Detection is entirely offline.

The options label describes the imported `patch_rt.mpq`, separately from the
app version and the engine's EUD timing profile. It cannot identify a Windows
StarCraft executable that the Android port never imports.

Detection tries three levels, in order:

1. SHA-256 of an exact reference archive.
2. A canonical stream of 29 decoded members: 11 DAT files, three scripts and 15
   UI/resource files. This survives a different MPQ packing layout and listfile.
3. The first 14 gameplay entries alone, reported as a broader data family.

Shared data are labeled with their observed release range. The supplied
1,085,206-byte archive matches the 1.15–1.16 resource family; it lacks the
`rez/spd_dlg.bin` added by 1.16.1. The options label is therefore
**Game-data patch: 1.15–1.16 (data match)**. Its gameplay tables alone also match
later releases, which is why looking only at units and AI would be misleading.

The probe reads the canonical installed file without opening or changing the
running engine. All hashes are recomputed on the I/O executor; there is no
size/mtime-only cache. The UI suppresses stale results after an import, directory
change, closed screen or newer request. Empty, missing, unreadable and malformed
archives remain distinct from a known version.

## Reference evidence

`tests/patch-version119-reference.json` contains source URLs, archive and
installer hashes, 29 member hashes, full/core stream hashes and reconstruction
evidence. The shipped source contains no game-data MPQs or installer executables.

Historical complete archives come from the SCDowngrader3 patch pack, the
separately identified `chenyur/patch_rt.SC2/original` reference, and the complete
1.02 installer archive. Official Blizzard installers supply the other references.
Their `patch.cmd` or `patch.txt` identifies the release, and their neutral
`patch.lst` identifies the archive members.

`scripts/bnupdate_delta119.py` reconstructs full-file and type 0 patch records
without executing downloaded code. Source size and CRC32 must match before a
delta is applied. The format contains no target CRC. All 12 present probe members
reconstructed from the small 1.02 installer independently match the complete 1.02
archive. Reconstructed later Brood War probes also match separately archived
reference data. `validation/bnupdate-delta119.json` records this decoder check.

Probe-only MPQs reconstructed for tests are never entered into the exact archive
lookup. Their catalog entries have `archiveSha256: null`. The alternate installer
named `BW_106b.exe` declares 1.06 internally and is recorded as another 1.06 source,
not an invented release label.

## Rebuilding the catalog

Run `python3 scripts/generate_patch_catalog119.py`; use `--check` to verify that
the checked-in Java matches its provenance. The generator only collapses
consecutive observed releases, so missing references never fill a range.

To add a complete stock reference:

1. Obtain a source with explicit release provenance and record its URL and hash.
2. Extract `patch_rt.mpq` without running downloaded code.
3. Build `tests/native_patch_probe119.cpp` against the selected engine headers
   and run it with the archive and an output-stream path.
4. Record the source archive SHA-256 and each decoded member's size and SHA-256.
   Hash the whole 29-entry stream for `detailSha256`, and its first 14 entries for
   `coreSha256`, including the unchanged 8-byte stream header in both hashes.
5. Add reviewed metadata to `tests/patch-version119-reference.json`, regenerate
   Java and run `tests/run_patch_version119.py` with the private corpus manifest.

For an official delta installer, `tests/reconstruct_patch_probe119.py` accepts
its path, source URL, reviewed release/product, caller-owned base MPQs and the
compiled extractor/probe. It writes a private probe-only MPQ, canonical stream
and hash-only JSON row. It refuses deltas without a source whose size and CRC
match. This reconstruction recipe was also checked against standalone 1.16.1.

## Limits

The catalog identifies observed data, not every possible archive modification
or localization. Localized-only archives can fall back to their broader gameplay
family. Changes to a probed gameplay file receive no false stock match; changes
to resources outside these 29 probes are outside the content-match claim.

Absence of a patch file does not identify 1.00 or 1.01. Remastered CASC packages do
not provide a classic `patch_rt.mpq`. These cases and arbitrary custom patches
are not falsely labeled as a known classic release. No physical Android UI test
is claimed by the host regression suite.
