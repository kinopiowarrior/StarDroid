# StarDroid 1.1.1 UMS test100

Test100 extends the shared EUD compatibility implementation. Original maps are
unchanged. No map name or hash selects a substitute trigger program. Overall
EUD support remains partial.

## Changes

- Implemented the independent moving-flingy animation operation using the
  original single-slot lifecycle, including random direction, movement,
  death, recycling and retained motion on reuse. Implemented the cursor-marker
  stop operation. All 69 recognized opcode effects now have handlers; that is an
  implementation inventory, not exhaustive script-combination coverage.
- Added the three remaining replay requirements and three replay actions.
  Native callbacks and the Android playback panel share pause, speed and
  multiplier state. Controls remain local to playback and survive seeking.
  Translated captions and numeric speed labels fit the existing panel.
- Corrected the raw parasite and blindness masks. Masked writes feed native
  vision, detection and cure behavior; blindness reads preserve all player
  bits. Neutral parasite vision and invalid visibility-mask handling follow
  the inspected original control flow. These fields participate in sync hashes.
- Preserved raw weapon hit-effect bytes while compiled maps stage their DAT
  data. Invalid effects still fail when consumed. All 228 unit types now decode
  collision extents as signed 16-bit values, matching the native loader and original
  collision instructions. Dying units support bounded subtract-and-restore
  reads of their owner/order tuple without permanent ownership mutation.
- Added a deterministic view of packed session metadata: participant count,
  trigger-owner starting console race and custom-solo status. It uses recorded
  session state during replay. This is a documented port projection, not full
  Storm or spectator emulation.
- Added native zlib MPQ decompression, including mixed PKWARE/zlib sectors,
  encryption and CRC-block layouts. Output lengths, checksums, malformed
  streams and archive bounds are checked. The small inflater's original
  sources, license and mechanical adaptation checks are included.
- Fixed replay admission for protected short string-table copies that the
  native map loader already ignores. Declared section truncation still fails;
  ordinary replay string tables retain their stricter validation.

Detailed scope and evidence: [animation](EUD_ISCRIPT100.md),
[replay controls](EUD_REPLAY_CONTROLS100.md), [vision](EUD_VISION100.md),
[raw data](EUD_STAGING100.md), [archive decoding](MPQ_ZLIB100.md), and
[session metadata](EUD_SESSION100.md).

## Map download and results

`StarDroid-EUD-test-maps100.zip` contains 25 unchanged original maps and 13
original CC0 regression scenes. Six original maps were added from scmscx.com.
The ZIP includes sources, exact hashes, profile results and scene instructions.
Maps are separate from the APK and source ZIP. Some regression checks are
harness-driven; opening a scene does not execute every source-test assertion.

Import the ZIP normally and select Use Map Settings. **Use Modern timing for
Personal Wall Defense VT5.** Classic/Modern remains an explicit lobby choice,
remembered per map; there is no hidden timing autodetection.

The authoritative scheduled results are [Classic](EUD_CORPUS_RESULTS100.md)
and [Modern](EUD_CORPUS_MODERN_RESULTS100.md), with exact source/input identities
in their machine-readable receipts. The new maps remain included when checks
fail. A missing harness for authored controls is distinguished from a diagnosed
unsupported field or incorrect gameplay behavior.

The completed matrix has 16 passing Classic profiles out of 25, and 3 passing
Modern profiles out of the 8 maps tested with that timing setting. Across both
settings, 17 distinct original maps pass a tested profile. All 44 previously
passing Classic mode checks and the previous Modern passes were preserved;
all five supplied maps retain their required checks. Single Dark Defense is
the newly passing original map, with both timing settings.

These tests cover bounded initial gameplay, selected authored input, saved
continuation and frame-by-frame replay from the declared human viewpoints.
Other peers are idle. They are not completed winning playthroughs or a measure
of the percentage of all EUD functionality implemented.

## Installation, saves and checks

Build 100 uses Android/simulation/replay/Nearby version 100, room protocol 73 and
save schema 13. Install the APK over the existing signed app. Use test100 on
every multiplayer device. It supports Android 8.0+, ARM64 and x86-64.

Genuine prior-build saves are migrated, including test99 ordinary, Classic
and Modern continuation. The independent flingy slot starts empty in older
schemas. New saves retain its complete active and dormant state. Malformed
candidate saves are rejected before replacing the live game.

Replay playback retains the exact-engine policy: test100 plays test100
recordings; older recordings require their matching engine. A friendly atomic
rejection is tested instead of assuming old simulations remain identical.

Final gates cover the new behaviors, prior ordinary UMS/campaign/networking,
animation parity, trigger VM, memory, input, saves, rendering and commands.
Both native ABIs, 50 JNI exports, signing, 16 KiB alignment, package contents and
clean source reconstruction are verified. The final release receipt is
`validation/ums-release100.json`; historical receipts retain their original
labels and are not presented as fresh test100 runs.

No physical Android, two-phone radio test, full playthrough or Gradle lint was
performed.

## Remaining boundaries

- Sight above 11 is still unsupported. Original God Tower maps retain their
  authored values; no unverified larger-radius or ignore-write policy replaces
  them.
- Animation handlers do not establish every combination. Recursive standalone
  initialization, immediate main-image destruction during a transition and
  arbitrary access to the standalone flingy pool remain limited.
- The capture-the-flag placement callback and full CTF lifecycle remain missing.
  Android retains its playback panel instead of authored replay-card layouts.
- Unknown memory fields, callbacks, archive-handle details and arbitrary native
  Windows code remain unsupported. The expanded corpus identifies further
  chat-state and authored unit-placement/control cases for future work.
- Sniper Sanctuary II now loads its mixed-compression archive and advances
  through the dying-unit owner reader, then stops at another dying-unit field
  (`CUnit +0xA0`). Bounce Ball advances past session metadata, then reaches an
  unsupported archive-handle field (`0x30000000`). 336 Bound reaches unsupported
  chat-box state (`0x68C144`). These maps remain in the download with their
  recorded failures. [Follow-up diagnosis](EUD_NEXT_GAPS100.md) separates
  restored reads from persistent mutations and UI input requirements.
- Timing/session views are bounded models. The legacy clock advances with
  simulation frames; terrain graphics edits do not automatically rebuild the
  separately stored path graph. Extreme signed collision boxes are not claimed
  to reproduce every retail overflow or reversed-geometry behavior.
