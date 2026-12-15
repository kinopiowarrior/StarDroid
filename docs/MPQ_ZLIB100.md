# Zlib and mixed MPQ sectors in test100

The unchanged **EUD Sniper Sanctuary II** archive revealed a missing MPQ codec:
its scenario uses zlib compression (`0x02`) and PKWARE-over-zlib (`0x0A`). This
was an archive loading failure before any EUD program executed.

The native loader now decodes zlib streams with bounded output, validates the
RFC1950 header and Adler32 trailer, and rejects truncated or malformed streams,
preset dictionaries, output overflow, and extra payload. Encrypted streams may
have at most three zero cipher-alignment bytes. The final zlib pipeline result
must exactly match the declared sector size.

Mixed compression runs PKWARE, then zlib, then Huffman, stereo ADPCM, and mono
ADPCM, following StormLib's decompression table. An end-aware bounded PKWARE
mode returns its actual intermediate length; existing direct-PKWARE behavior is
preserved. No arbitrary address or EUD opcode is bypassed by this change.

The inflater is Mark Adler's **puff2.3**, obtained from the zlib **v1.3.1** tag.
`native-engine/puff100.h` is an explicitly marked adaptation: header-only private
namespace, inline entry point, and per-call fixed Huffman tables to avoid shared
mutable initialization. The DEFLATE decoding algorithm is unchanged. The full
zlib license and copyright appear in that header and the packaged
`assets/native/puff-license.txt`. No external zlib runtime or host `-lz` link
dependency is added.

The untouched upstream files are included in `vendor/puff/`.
`tests/check_puff100.py` verifies their pinned hashes, mechanically reproduces
the limited adaptation, and verifies the packaged license verbatim. The codec
regression runner includes this provenance check.

| Primary source | Retrieved SHA256 |
| --- | --- |
| [zlib v1.3.1 puff.c](https://raw.githubusercontent.com/madler/zlib/v1.3.1/contrib/puff/puff.c) | `5b9d75aeb5baf3575415bc6ade3f2a02e50b6b971b3f8b4fda2b03543bc6e52f` |
| [zlib v1.3.1 puff.h and license](https://raw.githubusercontent.com/madler/zlib/v1.3.1/contrib/puff/puff.h) | `969b7be2a930db0cdcb19b0e5b29ae6741f5a8f663b6dba6d647e12ec60cfa8e` |
| [StormLib v9.30 SCompression.cpp](https://raw.githubusercontent.com/ladislav-zezula/StormLib/v9.30/src/SCompression.cpp) | `4fc88689eaa4f18f47294844d412f15ec019a064b6a4c30b8a1665a5e4a8852e` |

`tests/run_mpq_zlib100.py` checks stored, fixed-tree, dynamic-tree, multi-block,
and mixed-codec streams; malformed/truncated inputs; output guard bytes; encrypted
and checksum-table MPQs; raw/compressed sector transitions; and retained PKWARE,
ADPCM, and original archive extraction. AddressSanitizer and UndefinedBehaviorSanitizer
run on these native checks. Generated codec fixtures and the small playable
scenario are original CC0 content. The original community map is unchanged.

The focused development run passed **2,422 cases and 43,181 checks**. The complete original scenario is compared byte-for-byte with an independent
Python PKWARE implementation and Python's standard zlib decoder. That reference
adds only the verified `0x0A` composition to its test-local dispatch. This verifies
archive decoding; it does not establish a full playthrough of the map.

```bash
python3 tests/run_mpq_zlib100.py --data /path/to/game-data \
  --map '/path/to/EUD Sniper Sanctuary II.scx'
```
