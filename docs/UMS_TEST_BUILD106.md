# EUD test build 106

This update continues from the delivered test105 source. It fixes missing
briefing and on-screen text in protected maps, including the unchanged Single
Dark Defense upload, and checks remaining compatibility boundaries without
changing original maps.

## Text changes

- An incomplete duplicate STR or STRx section no longer replaces a usable text
  table. Native EUD memory, Java briefing text and map metadata agree.
- Classic string references use their low 16 bits at consumption, matching the
  original client's text and sound consumers. Extended STRx references remain
  full-width. Native trigger/objective values retain their original DWORDs.
- The Java event bridge accepts unsigned text and sound IDs. Padded classic
  references reach text lookup and real audio playback instead of disappearing.
- **App Options → Custom map text language** adds an explicit Korean option for
  legacy CP949 text. The default preserves existing archive-language behavior;
  valid UTF-8 is always read first. The selection applies to custom-map
  briefings, messages, metadata and authored player labels, including newly decoded content during saved-game continuation and
  replay playback. Campaign and interface languages remain independent.

The [text investigation](EUD_TEXT106.md) records the original-map evidence and
the exact classic instruction widths. The map archives and their text are not
rewritten.

## Compatibility and saves

Install test106 on every multiplayer device. Room protocol 76 and Nearby
build 106 reject mismatched older peers before gameplay. Replay engine 106 keeps
new recordings separate from older incompatible engine builds.

The native save format remains schema 18. Saves made by test105 with Single Dark
Defense's erroneous four-byte text allocation require a fresh match: their
missing original text state cannot be reconstructed reliably. Strict validation
remains enabled. Unaffected older saves keep their existing compatibility rules.

Keys Movement's obstructed multiplayer upward case remains unfinished. Bounce
Ball still reaches its documented classic placement nonprogress boundary;
ordinary solo is also prohibited by its original triggers. The Universe
investigation now traces its original wireframe check into an authored
out-of-range Wait player context; no unsupported layout or pointer behavior is
fabricated.

## Validation scope

All 11 required current-source reports pass. Single Dark Defense passes all four
Classic/Modern × solo/multiplayer profiles, including normal start/wave controls,
all 171 authored first-wave SCV spawns, 7,200 exact replay frames and 1,920 saved
continuation frames across those profiles. Its briefing and runtime messages
produce actual glyph pixels. The text gates also exercise protected classic IDs,
real audio consumers and explicit Korean decoding.

Retained ordinary UMS/audio gates pass, and 12 genuine schema 15/16/17/18 saves
pass 4,320 continuation frames. Mixed test105/test106 peers are rejected before
gameplay. Keys and Universe reports are diagnostic passes with map compatibility
explicitly false; no gameplay fix is claimed for those original failures.

The full test105 corpus remains historical evidence: 28 original maps, 80 passing
bounded modes. Test106 uses targeted validation for its changed consumers;
those 80 modes are not relabeled as a fresh complete corpus run. Full winning
playthroughs and physical Android/multi-phone checks remain separate work.

## Release files

The signed update APK contains fresh ARM64 and x86-64 libraries, uses the same
signing identity as test105, and passes 16 KiB alignment checks. The source ZIP
retains the prior source and adds the corrected consumers, tests and reports.
The separate map ZIP preserves all 106 previous maps and adds one positive CC0
text/sound fixture, for 107 maps total. The other 13 table-edge fixtures are
reproduced by the included test generator rather than listed as playable maps.
