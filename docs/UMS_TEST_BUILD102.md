# StarDroid 1.1.1 UMS test102

Test102 repairs map audio and extends the shared EUD runtime. Compatibility
remains partial. Map names and hashes do not select replacement trigger logic.

## Map audio

- Decode GSM 6.10 WAV49 (codec 49), using the official libgsm implementation and
  its bundled license. Independent PCM comparisons cover real imported map sounds.
- Expand bounded WAV format support and accept valid low sample rates, including
  a 2,500 Hz recording found in the map corpus. Keep Ogg playback working.
- Accept malformed trailing RIFF metadata when the declared format and audio
  data are complete. Truly truncated audio remains invalid.
- Search game archives for stock WAVs referenced by a map, while retaining
  authored map overrides and the current EUD archive search order.
- Skip missing, unsupported or damaged optional sounds with bounded diagnostics.
  A bad recording no longer interrupts trigger execution, transmissions or the
  Java event queue. Missing audio is not synthesized.
- Support MPQ compressed sectors with equal adjacent offsets as zero-filled
  decoded sectors, including Android import compaction. Descending, overlapping
  and out-of-archive offsets remain errors.
- Bound compressed and decoded caches, preserve active sound identity during
  cache eviction, and refresh resources after actual map, archive or live string
  changes. Saturate extreme sound durations instead of overflowing a signed int.

See [decoder scope](WAV_DECODER102.md), [optional audio flow](MAP_AUDIO102.md),
[MPQ sectors](MPQ_EMPTY102.md) and [corpus audio](AUDIO_CORPUS102.md).

The static inventory covers 572 sound-name references in 28 unchanged original
maps. The initial scan found 20 codec-49 references, 33 malformed trailing-metadata
references, and four files affected by empty MPQ sectors. After recovering those
four files and respecting RIFF boundaries, the final scan identifies 36 damaged
optional-metadata references: three recovered files also have damaged metadata
inside RIFF. Four recovered files separately have harmless bytes after RIFF.
Of 169 names absent from both map
and core archives, only five appear in WAV, trigger or briefing fields; the rest
are filename strings that may be unused or accessed dynamically. Static decoding
does not establish that every sound plays during a complete map playthrough.

## Shared EUD compatibility

- Complete destructive CUnit readers that temporarily write a pending Die order
  and restore a valid owner/order while the native unit still has its required
  memberships. Detached units cannot be resurrected through this path.
- Add documented raw unit-status bits and their native consumers. Raw memory
  edits do not fabricate command side effects or silently rewrite unit lists.
  Bound detection cleanup to the twelve actual players.
- Support the 49-byte scroll table through actual desktop, touch-edge and
  controller camera consumers. The camera ramp is a documented portable model.
- Support the resource HUD's packed origin and move the actual scaled resource
  display. This does not emulate arbitrary dialog children or callbacks.
- Make the flight-repulsion grid writable, with the actual native movement grid
  as active-cell backing. Preserve bounded unused and tail bytes using the
  documented portable allocation model.
- Save and validate the new state under schema 15, include simulation-relevant
  authored state in deterministic hashes, and retain local presentation state
  outside world hashes.

Details: [unit readers/status](EUD_UNITS102.md),
[camera and HUD](EUD_PRESENTATION102.md), [repulsion](EUD_REPULSE102.md).

## Maps and validation

The separate map archive contains 28 unchanged original maps and 29 positive
regression scenes. The six new scenes cover optional audio, empty MPQ sectors,
camera scrolling, resource-HUD placement, unit readers/status and repulsion.
Original map bytes and the 23 existing positive scenes are preserved. Intentionally
malformed negative fixtures remain in the source tests.

The final indexed evidence is `validation/ums-release102.json`. Original map
results distinguish bounded passes, unsupported operations and unexercised
authored input. A passing bounded run is not a complete winning playthrough or
an estimate of the percentage of all EUD functionality.

| Timing profile | Originals checked | Bounded passing profiles | Passing modes | Preserved prior modes | Human viewpoints | Exact replay frames |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Classic | 28 | 17 | 50 | 47 | 88 | 83,454 |
| Modern | 11 | 4 | 12 | 9 | 18 | 19,200 |

All 56 previously passing modes were preserved. 336 Bound newly passes in both
timing profiles. The profile rows overlap in original maps and must not be added
as distinct-map totals. See [Classic results](EUD_CORPUS_RESULTS102.md) and
[Modern results](EUD_CORPUS_RESULTS_MODERN102.md) for each map's exact outcome.

After a worker-session interruption, completed modes were reused only through
the unchanged runner's exact command, source, binary, input and log checks.
Unfinished modes resumed in separate output folders. Recovery provenance is
retained with the final corpus evidence; no incomplete run is counted as passed.

The audio sweep decodes 282 distinct recordings and safely rejects one empty,
malformed placeholder. It does not count that rejection as successful decoding.
The exact remaining map boundaries and next investigation targets are recorded
in [remaining EUD work](EUD_NEXT_GAPS102.md).

## Installation and limits

Use test102 on every multiplayer device. Android, simulation, replay and Nearby
builds are 102; room protocol remains 74. The APK retains its signing identity and
supports ARM64 and x86-64 on Android 8.0+. Older saved-game schemas migrate,
including genuine test101 ordinary, Classic and Modern snapshots. Replay
recordings require their matching engine version.

Unknown memory, arbitrary native callbacks, Windows x86 and DLL execution remain
unsupported. Other limits include sight above 11, full capture-the-flag lifecycle,
automatic path-graph regeneration after terrain edits, and some animation
combinations. The [GRP investigation](EUD_GRP_INVESTIGATION102.md) records actual
remaining failures; unsupported writes and payload guards are not bypassed.

No physical Android, two-phone radio test, full map playthrough or Gradle lint
was performed. See the release receipt for build, package, native behavior,
saved continuation, replay, Java and map-import validation.
