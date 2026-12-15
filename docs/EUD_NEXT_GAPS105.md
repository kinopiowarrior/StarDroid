# Remaining EUD boundaries in test105

Final integrated validation preserves all 70 baseline modes and passes 80 modes
overall. This file separates remaining limits from gaps that test105 implements.
Original maps and trigger programs remain unchanged; a passing mode is not a
complete winning playthrough.

## Current implementation limits

- The 69 recognized animation opcode handlers do not establish every authored
  combination. Recursive creation in a standalone object's Init and immediate
  destruction of the main image during a protected animation transition remain
  rejected. Some authored bullet-effect combinations also need further evidence
  and native behavior; ordinary Mind Control and Feedback abilities already have
  separate working spell orders.
- Image references must stay within supported imported assets. The new frame
  adapter accepts declared frames and complete source-backed zero-height headers;
  nonempty undeclared frames, out-of-file pixels, and missing LO/iscript frame
  data remain unsupported.
- Selection-circle remapping uses the three actual `tselect.pcx` rows, selectors
  0–2. Other consumed row selectors remain unsupported.
- Move Unit rejects a nonzero destination DWORD whose low byte is zero; the corresponding retail
  location-256 access is outside the supported location IDs and is not treated
  as Anywhere.
- Camera origins commit at deterministic trigger-owner/client pass completion.
  This reproduces the supported current/old-coordinate behavior, not the retail
  rendering cadence. Parallax buffers remain unsupported.
- Supported terrain edits update their live stores and local queries. They do
  not rebuild the separate path-region graph or every cached route. The original
  client also does not automatically rebuild regions merely because raw terrain
  bytes changed. No current accepted blocker demonstrates an explicit rebuild
  call that warrants a new bounded adapter.
- Additional structural unit fields and allocator changes remain limited to the
  verified native adapters. Raw free-list surgery is not covered by the expanded
  allocation and retained-unit support. The [common-memory document](EUD_COMMON_MEMORY105.md)
  details production-queue reservation exclusions and force-list/alliance rules.
- The capture-the-flag implementation covers the UMS/EUD flag lifecycle. It does
  not add a new lobby mode. Old saved inert beacons need a fresh match to gain
  the new lifecycle.
- A raw unit-dimension edit can leave a stationary preplaced unit's cached
  search rectangle inconsistent with its live dimensions. Original Bounce Ball
  reaches a placement search that cannot advance in this state. Classic retail
  disassembly and a [published original-author reproduction](https://staredit.net/sc1db/file/4041/)
  corroborate this failure class. A diagnostic prevents an indefinite hang;
  it does not make that map path playable or silently change collision rules.
- Exactly one initial human client has coherent local input memory in solo and
  network rooms. Maps with computer-owned local input code in multi-human rooms
  can require a separate EUD VM and local memory for each physical client. That
  architecture is not implemented, and departing players do not change an
  initially multi-human match into the single-client case.

## Evidence still needed

Keys Movement's obstructed multiplayer sequence remains unresolved. Solo and
unobstructed four-direction movement are separate results; the static retail
collision and selection evidence does not prove full execution parity.

Bounce Ball also explicitly rejects ordinary solo sessions in its own trigger
program. A genuine one-human network room avoids that authored restriction, but
still encounters the placement limitation above. No trigger, session flag or
map archive is changed to bypass either condition.

Full winning playthroughs, physical Android controls and multi-phone radio
behavior require separate testing. Bounded native runs, mocked transport tests,
Android compilation and APK checks cannot establish those results.

The remaining original-map results need different kinds of follow-up:

| Map/context | Final result and remaining work |
| --- | --- |
| Bounce Ball, both timings | Startup stops at the precise placement diagnostic; actual ball-control acceptance remains unfinished. |
| Keys Movement, obstructed multiplayer | Right then up ends at (239,320); the upward case remains unresolved. Solo and unobstructed loops pass. |
| Universe, both timings | The action-player context `0xFFFF1571` remains unsupported. The newer/64-bit layout diagnosis is still provisional. |
| Random Hero, Modern | Original right-button control/save/replay passes. The generic movement test selects the intentionally immobile input proxy and remains failed. Classic still reaches a startup guard. |
| God Tower 4/5 | Modern multiplayer and viewpoints pass. Solo triggers an authored defeat; Classic reaches an authored speed guard. |
| Sniper Sanctuary | Multiplayer and viewpoints pass in both timings. Early solo death prevents the requested duration/save profile. |
| Futbol, Classic | Multiplayer and viewpoints pass. No-opponent solo victory at frame51 has its own terminal/save/replay proof; the longer duration gate remains failed. |
| Korean Zombie Invasion, Classic | Multiplayer and viewpoints pass. The solo input profile supplies insufficient native gameplay activity. |
| Personal Wall Defense | Modern bounded profiles pass; Classic reaches an authored speed guard. |

These retained failed profiles are not all engine faults. They stay visible so
authored outcomes, unsuitable input profiles and unsupported behavior cannot be
silently counted as full compatibility.

## Outside the agreed target

Arbitrary Windows machine code/DLL execution, full newer-client or 64-bit layouts,
arbitrary custom dialogs/native callbacks, and unrestricted graphics-memory or
allocation emulation remain excluded. The Universe layout diagnosis is still
provisional; its actual failing classic context must remain visible in the
corpus results.
