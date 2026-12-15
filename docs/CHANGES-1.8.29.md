# StarDroid 1.8.29

Weave is now the only map bundled with the app. The five bundled UMS examples
were removed from the APK. On upgrade, their unchanged automatic copies are
hidden from the map browser. Their files remain available to old saves and
replays. Recognizable imports, renamed copies, modified maps, and maps with
missing or ambiguous origin metadata remain visible. An older identical import
with the same bundled-origin label cannot be distinguished from the automatic
copy; importing it again restores its listing without losing the retained file.
Campaign missions still come from the user's game data.

Poker Defense 7.1.4 and 7.1.7 now receive Modern timing, 64-bit wireframes, and
strict EUD checking when starting a new game without valid saved settings for
that map. Recognition uses the exact scenario CHK digest, not a filename or
version label. Existing per-map choices, saves, replay setup, and unrelated maps
are preserved. A previously saved Classic setting is not silently replaced.

The EUD runtime adds six bounded read views for player unit/building loss and
kill totals and destruction scores. These read the engine's authoritative
scenario counters. They support the temporary subtract-and-restore reads used
by EUD bytecode; unsupported persistent writes still fail rather than silently
changing detached values. These views remove the newly reproduced startup
blocker in Poker Defense 7.1.7. The map archive itself is not modified.

These changes do not implement Windows code execution, arbitrary process
memory, or a full x86 emulator. Poker acceptance is bounded by the original-map
milestones and continuations in `validation/poker171.json`; it is not a complete
playthrough or a guarantee for every Poker revision or EUD map. The supplemental
7.1.7 combat check cleared the first 30-enemy wave and reached round 2 with all
30 lives using normal commands. Save/replay continuation was checked separately
through frame 900 around the first hand.

This release is app version 1.8.29, Android version code 171, with the unchanged
signing certificate. New recordings use replay engine 171. Nearby and room
multiplayer require protocol build 171 so mixed simulation versions cannot
join. Save schema 28 preserves the new capability; schemas 1 through 27 still
load with it disabled. Supported earlier app replays likewise retain their old
EUD view. The new score bases participate in synchronization hashes only when
the new capability is enabled.

See `VALIDATION.md` for executed checks and their limits. No physical Android
device performance, graphics, touch, battery, or two-phone radio test is claimed.
