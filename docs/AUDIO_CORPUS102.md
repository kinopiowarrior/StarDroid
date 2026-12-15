# Original-map audio coverage — test102

The inventory inspects the unchanged 28-map corpus. It retains raw CHK filename
bytes and examines STR/STRx audio names, the WAV table, and TRIG/MBRF sound
references. It resolves embedded assets and the three original game archives
through the production MPQ reader. Map archives and recordings are never
modified or added to the source release.

The baseline inventory found 572 static sound references: 298 readable embedded
assets, 101 available only in the game archives, 169 absent from all four lookup
locations, and four embedded MPQ extraction errors. Those four errors were
bounded empty sectors in Bounce Ball; `docs/MPQ_EMPTY102.md` records the reader
fix and independent reference evidence.

Of the 169 absent names, 164 are filename strings alone and five have explicit
WAV/TRIG/MBRF references. Of the 101 game-archive-only names, 41 have explicit
references and 60 are strings alone. These totals must not be presented as the
number of sound errors a player will hear; dynamic EUD filename use and actual
trigger reachability require separate runtime evidence.

Twenty references use GSM 6.10 WAV codec 49, representing 19 distinct recordings.
Another 33 references contain complete audio followed by damaged optional WAV
metadata. Those represent 28 distinct recordings. A corrupt trailing metadata
chunk is different from a truncated declared audio payload: actual payload
truncation remains rejected. Some assets also contain archive-protection bytes
past a valid RIFF boundary, which are excluded from WAV chunk parsing.

The focused decoder receipt, `validation/audio102.json`, compares its declared
original subset and generated signals with independent decoders. The broader
`validation/audio-corpus102.json` receipt runs the final native decoder on every
distinct available embedded or game-archive recording in the final inventory.
It records sample counts, input/output hashes, logs, and all missing names. The
separate audio-flow gate exercises real trigger playback, transmissions,
fallback lookup, cache invalidation, save continuation, and replay.

The final sweep resolved 403 references: 302 embedded and 101 from the original
game archives. All four MPQ extraction errors are gone. Across 283 distinct
available clips, 282 decode successfully, producing 61,385,423 samples.
Three recovered Bounce clips also have damaged optional metadata after complete
audio inside their RIFF boundary, bringing the final inventory to 36 such
references and 31 distinct recordings. All four recovered clips separately have
4,096 bytes outside RIFF; those bytes are not parsed as WAV chunks. There are no
truncated declared audio payloads among these available recordings.

The remaining clip, Zerg Special Force's 58-byte `Notting.wav`, has no audio
payload and declares a 40-byte format extension in a chunk with zero available
extension bytes. The native decoder safely rejects it. Independent FFmpeg also
produces zero samples and reports an empty output. The receipt retains its
complete bytes, structural RIFF parse, both decoder logs and hashes. This is
counted as a verified malformed/empty rejection, never a decoded recording;
`allAvailableClipsDecoded` remains false. The audio-flow receipt proves optional
decoder failures do not abort trigger processing in its authored fixtures.
Playback of this particular original map's `Notting.wav` triggers is not claimed.

These checks establish static asset compatibility and the explicitly tested
runtime flows. They do not imply every original map sound trigger was reached,
that every original map is playable, or that physical Android speaker output
was tested. Missing files are not replaced with synthesized audio.

Reproduction uses the source-pinned extractor from the MPQ gate and decoder
from the audio gate:

```sh
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
python3 tests/inventory_map_audio102.py \
  --maps /path/to/original-maps --data /path/to/game-data \
  --manifest tests/eud_maps102_sources.json \
  --extractor /path/to/mpq-gate/extract-map-audio102 \
  --output /path/to/final-inventory
python3 tests/run_audio_corpus102.py \
  --inventory /path/to/final-inventory/inventory102.json \
  --output /path/to/final-audio-decodes
```

LeakSanitizer cannot initialize under the host's ptrace environment; only leak
checking is disabled for the sanitizer-built extractor. AddressSanitizer and
UndefinedBehaviorSanitizer checks remain enabled.
