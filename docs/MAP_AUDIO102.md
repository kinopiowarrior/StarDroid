# Map audio handling in test102

Map audio now uses the same bounded native decoder as normal gameplay sound.
The decoder changes and codec-specific limits are documented in
[WAV_DECODER102.md](WAV_DECODER102.md).

## Resource resolution

A CHK sound string can name a recording imported into the map or a stock game
recording that the map does not contain. Lookup now tries the authored map
resource first (including the original campaign prefix), then the unprefixed
map path where applicable, then the game archive search. The final search uses
the active virtual Storm archive order, including SCMLoader edits. It does not
replace a present but damaged map recording with an unrelated stock recording.

The production MPQ lookup already treats ASCII case and slash direction as
equivalent. The adapter preserves raw path bytes and does not guess a basename,
strip directories, or substitute a similarly named file. Live EUD string data
is read for each request, so a changed STR path no longer keeps old audio.

The unchanged original-map inventory found stock-only references used by actual
TRIG actions in nine originals, including Tank Defense Kai, HeroCraft, the PVE
missions, Binggeul and Universe. Other sound-looking strings in the inventory
are unused references; inventory coverage does not establish trigger execution.

## Optional failures and diagnostics

Missing resources, unsupported formats and genuinely damaged recordings are
optional presentation failures. They no longer escape unit-sound loading or
the campaign speech/effect JNI calls, stop a simulation step, or interrupt the
remaining Java event batch. Briefing/in-game captions, portraits and authored
waits still continue. A failed new voice stops the prior voice rather than
leaving unrelated speech playing.

A failed recording is cached for the current resource context. Repeated Play
WAV actions therefore do not repeatedly decode it or flood the screen. Native
diagnostics retain up to 16 distinct path/reason pairs and a total failure
count. Each retained field is at most 192 ASCII bytes; non-ASCII path bytes are
escaped for safe diagnostic transport. These are diagnostic entries, not
command/error-banner messages. Actual decoder errors remain visible there;
a skipped recording is never reported as successfully decoded.

This policy is limited to optional scenario/unit audio. It does not suppress
unsupported EUD operations or make absent sound content available.

Valid unusually long recordings use a duration capped at `INT_MAX`
milliseconds before crossing the integer JNI boundary. Low sample rates can
reach this limit with a small recording. Native trigger waits and Java briefing
timers keep positive durations when authored waits are added or subtracted.

## Cache and lifetime rules

- Raw scenario resources: at most 128 STR ids and 128 MiB total source bytes.
- Decoded optional recordings: at most 64 ids and 16,777,216 float samples
  (64 MiB). Larger valid recordings may play within decoder limits. Up to 128
  weak identities let repeated effects reuse PCM while a voice still owns it,
  including after entry-count or sample-budget eviction from the strong cache.
  These identities retain no PCM after its final voice/reference ends. A voice
  restart resolves its clip before releasing the previous voice reference.
- Positive and negative entries refresh when the original map reader, mounted
  archives, campaign prefix, active archive order or requested live STR path
  changes. Restoring a save into the same UI object also rechecks order/path.
- Storage eviction leaves resource identity unchanged. Retained and weak
  decoded entries carry their authored path, so a later STR edit is detected
  even if its raw bytes/path were evicted. Editing one sound path preserves
  unrelated active clips.
- Unit sound handles are released on resource changes and their slots reused.
  Active voices keep their own shared PCM until completion.
- Trigger effects coalesce by STR id and decoded clip identity. A new path on
  the same id may start its new sound while the prior clip finishes. The mixer
  checks all effect channels before choosing an empty slot.
- WebAudio's matching release import invalidates pending decodes by generation,
  so an old asynchronous completion cannot fill a recycled handle.

The caches and diagnostics are presentation state. They are not serialized or
included in world/network hashes. Original archive identity and EUD STR/order
state remain subject to the existing save/replay validation.

## Validation

Run the focused gate with:

```sh
python3 tests/run_audio_flow102.py --data /path/to/classic-game-data \
  --output /path/to/audio-flow102 --java-home /path/to/jdk
```

The gate executes the production native resource loader, decoder, mixer,
scenario adapter and cache lifecycle. It also compiles the actual Java campaign
presenter with a stub of the native optional-audio return contract, and executes
the production WebAudio import blocks with a controlled asynchronous decoder.
The receipt is `validation/audio-flow102.json`.
The native and Java checks include exact integer-limit arithmetic, actual
low-rate PCM on both sides of the limit, emitted transmission events and the
following scheduler ticks.

The final frozen-source gate passed 1,191 native checks, 17 checks using the
actual Java campaign presenter, and 20 checks using the production WebAudio
blocks. Native regressions exercise count and sample-budget eviction of decoded
clips, count and byte-budget eviction of raw audio, oversized PCM, weak-reference
expiry, voice restarts, STR replacements after eviction, unrelated active sounds
and empty effect-channel slots. Source, core-data and generated-fixture hashes
remained unchanged throughout the run.

`eud-audio102.scx` is an original CC0 positive scene containing synthetic PCM,
a stock sound reference, an authored transmission and a synthetic GSM 6.10
recording. The native gate checks authored actions, save continuation and exact
replay across two viewpoints: three effects and one transmission, 120 saved
continuation frames and 480 exact replay frames. Malformed/missing helper
fixtures remain tests only and are excluded from the downloadable positive map set, as are the
entry-count, sample-budget and oversized-clip cache fixtures.

This is host validation. No physical Android speaker or full-map playthrough
is claimed by this gate.
