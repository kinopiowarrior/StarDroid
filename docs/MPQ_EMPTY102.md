# Empty stored MPQ sectors — test102

Four WAV members in the unchanged **EUD Bounce Ball II 0.8** original failed
before the WAV decoder ran. Their sector tables contain a bounded pair of equal
offsets: a sector with zero stored bytes. The prior reader rejected every equal
pair as an invalid offset.

The native reader now fills the corresponding decoded sector with zeros.
Descending offsets, overlap with the sector table, and offsets beyond the
physical archive remain errors. A protected `0xffffffff` compressed-size field
does not relax the physical bounds. The decoder never reads a codec byte or
neighboring file data for an empty sector.

The Java imported-bundle compactor also preserves empty sectors while changing
FIX_KEY encryption offsets. Empty spans are copied without reading or writing
payload bytes; the encrypted table and other sectors are rekeyed normally.

## Evidence and scope

The behavior is independently documented in the pinned
[StormLib `ReadMpqSectors` implementation](https://github.com/ladislav-zezula/StormLib/blob/116135c27e8c0dcf8ea0a0c549a6d737ce10fc73/src/SFileReadFile.cpp): when a compressed sector's stored size is zero,
it fills the full decoded span with zeros. This source is a behavior reference;
no StormLib implementation was copied into production.

The original Bounce Ball entries all use flags `0x80000200`, a protected
compressed-size field, and 4096-byte sectors. Independent Python inspection of
the archive's hash/block/sector tables determines the exact zero spans, which
are then compared with native output. Each extracted file contains 4096 bytes
beyond its own declared RIFF boundary; those trailing archive bytes are not all
zeros and are not additional WAV chunks.

| Member | Extracted bytes | RIFF bytes | Empty final sector bytes |
|---|---:|---:|---:|
| `staredit\wav\Water.wav` | 119,438 | 115,342 | 654 |
| `staredit\wav\WaterBounce.wav` | 9,460 | 5,364 | 1,268 |
| `staredit\wav\Main.wav` | 422,664 | 418,568 | 776 |
| `staredit\wav\se14.wav` | 15,866 | 11,770 | 3,578 |

The focused gate verifies 276 synthetic cases and 5,412 native checks under
AddressSanitizer and UndefinedBehaviorSanitizer, including empty sectors at the
start, middle and end, fully empty files, mixed codecs, encrypted tables and
checksum tables. Six actual Java compactor cases include two valid native
roundtrips and four rejected malformed inputs. All four unchanged original WAVs
extract successfully and decode to nonempty PCM through independent FFmpeg.
These checks establish archive/audio behavior, not a completed map playthrough.

The final receipt is `validation/mpq-empty102.json`; development receipts are
kept outside the source release. Retained zlib, PKWARE and ADPCM coverage remains
in `validation/mpq-zlib102.json`.

```sh
python3 tests/run_mpq_empty102.py \
  --map /path/to/EUD-Bounce-Ball-II-0.8.scx \
  --storm-reference /path/to/pinned-SFileReadFile.cpp
```

The separate map pack includes `eud102-mpq-empty-sectors.scx`, an original CC0
scene whose complete CHK survives encrypted, mixed-compression and empty-sector
storage byte for byte. Malformed archive fixtures are not included in that pack.
