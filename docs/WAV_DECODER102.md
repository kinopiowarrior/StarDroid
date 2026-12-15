# WAV decoding in test102

Test102 fixes two observed decoder failures in unchanged community maps:

- Decimal codec **49** is Microsoft GSM 6.10 (`0x0031`), not ordinary PCM.
  The native mixer now decodes its 65-byte blocks into 320 mono samples.
- Many reported “Truncated WAV” files contain complete `fmt` and `data` chunks
  followed by damaged optional metadata. That metadata no longer prevents the
  complete audio from playing. Actual truncated audio still fails decoding.

The recovered Bounce Ball `Main.wav` also uses a valid **2,500 Hz** sample rate.
The old 4,000 Hz lower bound was artificial. WAV now accepts positive rates up
through the existing 192,000 Hz ceiling; the native mixer resamples them normally.

## Formats

| WAV format tag | Decoded samples |
|---|---|
| 1, PCM | Unsigned 8-bit; signed 16-, 24-, and 32-bit; mono/stereo |
| 2, Microsoft ADPCM | Mono/stereo, with the file's validated predictor coefficients |
| 3, IEEE float | 32- and 64-bit; mono/stereo; finite values representable in the native float mixer |
| 6 and 7, G.711 | A-law and mu-law; mono/stereo |
| 17, IMA ADPCM | Mono/stereo; valid block headers and channel interleave |
| 49, Microsoft GSM 6.10 | Mono, 65-byte blocks, 320 samples per block |
| 65534, extensible WAV | PCM and IEEE-float subtypes; PCM valid bits are left-aligned |

Existing mono/stereo Ogg Vorbis playback is retained, including Ogg recordings
with a `.wav` filename. Other compressed WAV tags remain explicit unsupported
formats. Floating-point headroom is preserved until the mixer applies volume
and clips the final output; non-finite/unrepresentable samples are rejected.

## Container and memory rules

A valid RIFF end inside the physical file is respected. Bytes beyond it can be
MPQ padding or protection data and are not treated as new chunks. An oversized
or unusable outer RIFF size does not permit an out-of-bounds read: actual bytes
remain the hard bound. Inside that bound, a complete audio payload can survive
truncated optional trailing metadata. A truncated `fmt` or `data` chunk cannot.

Chunk arithmetic, channel count, sample rate, block sizes and codec extensions
are checked before accessing their payloads. The input limit remains 128 MiB,
and decoded output remains limited to 33,554,432 float samples (128 MiB). A compressed
`fact` sample count can trim block padding; it cannot enlarge the decoded stream
or trigger an allocation from an untrusted duration claim. Partial GSM packets,
invalid ADPCM predictors and incomplete stereo IMA groups are rejected.

The audio handle registry can release and reuse slots. Already-playing voices
retain their shared clip until they finish. Trigger-effect coalescing requires
both the same sound ID and the same cached clip, so a changed EUD sound path
can play its new recording while the old clip finishes. Optional-audio error
handling and resource lookup are covered separately by the audio-flow tests.

## Source and license

The decoder uses [libgsm 1.0.24](https://www.quut.com/gsm/) from its authors,
Jutta Degener and Carsten Bormann. The downloaded source archive SHA-256 is:

`a3c40c6471928383f4abfcb2e8f24012a1f562be2f17b8d672145d5986681a92`

Seven original `.c` files remain byte-for-byte unchanged. Two headers only gain
a conditional guard around their C-linkage wrappers, allowing this single
translation-unit integration to keep every codec symbol private. The original
headers are retained alongside them. `vendor/libgsm/UPSTREAM.json` records all
identities and adaptations. No downloaded build script, installer or binary was
executed. The permissive copyright notice is retained in the source and APK.

Primary references:

- [Microsoft's GSM610 format example](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-rdpeai/5060513b-a68e-4dbe-bb64-232b702fa333)
  identifies codec49, mono, block alignment65, and 320 samples per block; its
  examples also confirm declared rates beyond 8 kHz.
- [The libgsm authors' format notes](https://www.quut.com/gsm/) explain the
  Microsoft packing: decoding consumes 33 bytes then32 bytes, carrying the
  shared nibble in the decoder state.
- [FFmpeg ADPCM reference](https://github.com/FFmpeg/FFmpeg/blob/92457ada93cf5d593d23cc18cd040a91532b6943/libavcodec/adpcm.c)
  and [libsndfile IMA reference](https://github.com/libsndfile/libsndfile/blob/396a715daeae7316f047ee220b364ab983b66df4/src/ima_adpcm.c)
  were inspected as independent algorithm references. Their code is not vendored.

## Validation

`validation/audio102.json` records the current source and input hashes, compiler
commands, binaries, complete logs and each sample comparison. The gate covers:

- **57 original-map audio references, 51 unique recordings:** the 20 codec49
  references (19 unique), 33 initially accessible trailing-metadata references
  (28 unique), and four recovered Bounce Ball recordings. Three of the recovered
  recordings also have damaged optional metadata inside RIFF, bringing the final
  corpus metadata-damage count to 36 references / 31 distinct recordings. All
  four recovered recordings separately have harmless bytes beyond RIFF.
- **76 independent decoding comparisons**, covering **18,434,316 exact float
  sample values**. FFmpeg's native `gsm_ms` decoder is used for GSM comparisons,
  not its libgsm wrapper. The IMA comparison uses libsndfile's reference
  shift/add rounding; FFmpeg uses a different multiply-rounding variant.
- **963,667 native checks and 963,667 ASan/UBSan checks**, including malformed
  chunks/headers, actual truncated data, GSM packet boundaries, output limits,
  low-rate resampling, float headroom, handle reuse, concurrent GSM decoders,
  1,500 randomized two-packet GSM files, and 2,000 RIFF mutations.
- The retained PCM/IMA/mixer checks and **24 original Ogg clips**, including
  malformed pages, CRC checks, stream identity and concurrent decoding.

The small original tone at `tests/fixtures/audio102/gsm610-original-tone.wav`
is CC0 and has reproducible PCM/encoding provenance. It is included in the
separate positive audio regression map. Original game/map recordings are not
included in the source package.

Run `tests/run_audio102.py --inventory /path/to/inventory102.json`, adding
`--extra-wav /path/to/recovered-original.wav` for additional extracted originals.
The inventory comes from `tests/inventory_map_audio102.py`; game data and maps
remain caller inputs. FFmpeg and libsndfile are test tools only, not app
runtime dependencies. These are host decoding/mixing checks, not a physical
Android speaker test or a full map playthrough.
