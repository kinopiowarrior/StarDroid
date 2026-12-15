# Protected classic MPQ headers, build 92

The random corpus exposed an archive which was valid after a 1,024-byte protection prefix. The old native reader assumed the MPQ header began at byte zero, followed fake offsets, and failed with `paged_reader: attempt to seek past end`. The correction reads the original file in place; it neither strips the prefix nor rewrites the imported map.

## Observed archive

Source: https://scmscx.com/map/97RxyDYs

Archive SHA-256: `6b360631a890d7db14f25cfb28723fb1379559fecb63eebde13f27a02d9500fa`, length 1,563,825 bytes.

Scenario CHK SHA-256: `4ca8d6014e435b1e47656ce82647f0104184e99d2ac9b945e1126873b75aa336`, length 372,004 bytes. This exactly matches the site's independently reported CHK digest.

The headers at offsets zero and 512 both claim a 16-byte header and are decoys. The usable classic header at offset 1,024 has deliberately scrambled header-size/version fields and a hash-table count with high protection bits. Valid table offsets are relative to that header. This map also contains EUD conditions; successful archive extraction does not establish gameplay support.

## Change and bounds

`patches/native-mpq92.patch` scans 512-byte boundaries for an MPQ signature and a header size of at least 32. Table lengths are masked to the classic 28-bit count and checked against the remaining physical file before allocation. The low byte of the sector exponent is used, with values above 22 rejected before shifting. Sector buffers are limited to the file's uncompressed length plus encryption padding, avoiding enormous allocations for tiny files with large valid exponents.

The archive base is added to table and sector I/O offsets. Encrypted `FIX_KEY` derivation continues to use the original relative file offset. File spans are validated before opening data. The change retains the existing classic format and codecs; it does not promise support for every MPQ version or every map protector.

Primary implementation references used for the classic protector behavior:

- StormLib header search, header-size threshold and protected count handling: https://github.com/ladislav-zezula/StormLib/blob/master/src/SFileOpenArchive.cpp
- StormLib classic header normalization, table bounds and sector-size byte: https://github.com/ladislav-zezula/StormLib/blob/master/src/SBaseFileTable.cpp

## Verification

`tests/run_mpq92.py` creates original deterministic fixtures. It checks raw and sector-packed files at prefixes 0, 512, 1,024 and 4,096, encrypted `FIX_KEY` variants, fake headers, protected high count/sector bits, scrambled classic metadata, tiny files with huge sectors, truncated headers/tables, invalid offsets/counts/file spans, and overflow exponents. Real bundled compressed archives are also checked behind prefixes. Old-reader negative controls demonstrate the prior failure.

The final integrated engine passed 44 synthetic/bundled cases, all 40 community CHK extractions with exact site digests, and six core-asset comparisons against baseline91. Inputs are hash-checked before and after execution. `validation/mpq92.json` binds results to the source and executable hashes.

```sh
python3 tests/run_mpq92.py --engine-dir native-engine \
  --baseline-engine /path/to/prepared-baseline91 \
  --corpus-dir build-native/ums92-maps --data /path/to/core-mpqs
```

Neither community archives nor core game assets are included in this test's source distribution.
