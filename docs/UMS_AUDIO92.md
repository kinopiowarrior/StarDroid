# UMS audio compatibility, build 92

The uploaded `Lurker Defense SOLO 1.37.scx` does not contain an invalid WAV. It contains 24 valid Ogg Vorbis recordings: 22 mono and two stereo, at 22,050, 44,100, or 48,000 Hz. The map's Play WAV/briefing references point to `.ogg` files. Build 91 sent them to a RIFF-only decoder and raised `Invalid WAV`; this was reproduced with its original decoder.

`native/audio.h` now detects Ogg by its file signature and decodes it into the existing native float mixer. The same path covers map effects, transmissions, briefing audio, and ordinary sound loading. No WAV conversion or map editing is required. Original PCM 8/16-bit and IMA ADPCM WAV playback remains supported.

Ogg support uses the unmodified **stb_vorbis 1.22** decoder pinned to [upstream commit 003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5](https://github.com/nothings/stb/tree/003501f6d7a8668ce8b6d875e34dd97ad0d5d5b5). Source hashes and the selected MIT license are recorded in `vendor/stb/UPSTREAM.json`. The complete license is also included in the APK at `assets/native/stb-vorbis-license.txt`.

## Bounds and malformed audio

- Encoded input is limited to 128 MiB; decoded float audio is limited to 32 million samples (128 MiB).
- Vorbis setup/codebook work uses a fixed 16 MiB arena, and decoding is serialized to protect the decoder's process-global initialization.
- The container is checked for complete pages, CRC checksums, stream identity, sequence continuity, packet continuation, and a valid final granule count before decoding.
- Only mono/stereo, 4,000–192,000 Hz audio is accepted. Chained streams, unsupported codecs, damaged pages, nonfinite output, and inconsistent final sample counts produce specific errors.
- WAV PCM must contain complete channel frames with matching block alignment. This also closes a prior partial-stereo-frame path that could leave the mixer with zero complete frames.

These bounds do not imply complete decoder security verification or support for every historical Vorbis feature. The upstream decoder does not support pre-2004 floor-0 streams or concatenated Vorbis streams.

## Reproduction

The caller's map and original game archives remain external. Run:

```sh
python3 tests/run_ums_audio92.py \
  --data /path/to/caller-game-archives \
  --map '/path/to/Lurker Defense SOLO 1.37.scx' \
  --sanitize
```

The runner extracts the 24 recordings into the ignored build directory, builds native decoder/runtime probes, and writes `validation/ums-audio92.json` with input/source/executable hashes. Codec tests check nonzero mixed output and completion for every recording, PCM/IMA regressions, malformed/truncated containers, CRC-valid invalid parameters, deterministic mutations, and concurrent decoder callers. ASan and UBSan are enabled by `--sanitize`; LeakSanitizer is disabled because the execution environment runs under ptrace.

The runtime probe loads the actual map, resolves recordings through `mission_sound`, mixes all 24 recordings through the actual map asset resolver, handles the natural initial Play WAV event at frame 79, advances 6,000 frames, and verifies a simulation-world save/restore. Its exact event/frame counts are in the report. This is bounded host-native playback, not a completed winning playthrough or a physical Android speaker test. Audio does not change deterministic UMS wait durations: those still use the map's authored trigger duration.

## Separate map-capacity limitation

The audio error is fixed, but this particular map also exceeds the engine's classic 1,700-unit capacity. Its 2,248 non-starting UNIT records include 2,049 eligible records even with the other human slots closed. The unit pool is full at initialization and remains full at frame 240; direct creation at valid, walkable selector positions fails with engine error 61 (cannot create more units). The triggers execute, but the authored Warbringer difficulty chooser and powerups cannot be created. This is separate from sound decoding, and the test does **not** claim that later waves or a full playthrough work. A host-only census is retained in the ignored build directory; caller map bytes were not modified.
