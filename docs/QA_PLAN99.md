# Test99 acceptance plan

Historical receipts remain historical. New99 receipts must identify the current
source hashes and immutable inputs; a successful old receipt alone is not a99
pass. Final runs start after production sources and reconstructed engine freeze.

## Shared timing profiles

- Distinguish legacy98 migration, Classic1.16.1 and ModernEUD explicitly.
- Cover solo/network mode, all seven speeds, each supported provider rate,
  authored speed-table writes, arithmetic boundaries and invalid configuration.
- Persist profile/rate across save, replay, seek and multiplayer setup; include
  shared timing state in deterministic hashes. Local presentation must not choose
  a different profile from the host.
- Old schema11 and older saves must preserve their old timing contract. Native
  replays remain exact-engine only; genuine98 files must fail with a clear version
  message before replacing the live99 game.
- Verify final native values and actual pacing at the Java/native boundary.
- Run unchanged God4/God5/Wall originals through their authored checks; retain
  later failures. Startup alone is not gameplay evidence.

## Animation effects

- Validate original1.16.1 instructions statically, without executing the PE.
- Compare newly supported effects using compiled and mutable/raw execution.
- Check signed coordinates, elevation, LO offsets/wrapping, operand advancement,
  missing assets, image allocation failures and save continuation where relevant.
- Run the retained normalized complete-world compiled/raw differential through
  movement, spawning and a five-wave defense, including actual combat/deaths.

## Save migration and retained behavior

`run_eud_save99.py` compiles the current reader and uses genuine unchanged95,
96,97 and98 exporters. Cached exporters are admitted only after source, binary
and input hashes match. Saves are freshly exported for each final run.

The98 fixture stores the exact25-byte host, a raw-animation sparse extent and
live raw-image cursors, and records240 actual continuation frames. The99 reader
compares the complete schema11 saved-state projection for every frame, then
checks schema12 roundtrip and old framezero timing migration. The untouched98
exporter also records and self-replays720 frames for ordinary andEUD fixtures;99
then verifies clear version rejection and atomic live-game preservation. These
old replay self-checks establish fixture provenance, not99 replay compatibility. The95/96 ordinary
fixtures are already ended: these establish ended-state migration only. Their
EUD fixtures and both97/98 fixtures exercise240 actual continuation frames.

The original color fixture uses authored COLR22 bytes, including the active
player. Both timing profiles must advance240 movement frames, resume160 saved
frames, and replay240 frames from each of three viewpoints. Header, saved and
live color identity are checked independently. Rebuilt classic replay blocks
with valid CRCs admit UMS255 and reject UMS256/UINT32_MAX and ordinary16/22 before
replacing a live game. This preserves raw map identity and the existing bounded
rendering fallback; it does not claim original palette-overrun visuals.

Fresh99 wrappers retain memory/VM/input tests, UMS labs and unit names, research,
Drone cancellation, vision, triggers, ordinary lockstep/save/replay, Java room
protocols, host identity, chat, real desktop sockets, pacing and storage tests.
Unsupported audio-map or physical-phone runs must remain explicitly unclaimed.

## Original maps and packages

Every required map/mode must reach its declared gameplay depth and demonstrate
movement or authored waves, exact saved continuation, frame-by-frame replay and
shared-state equality across available human viewpoints. Other human peers are
idle. This is bounded coverage, not a completed win in every map.

Test maps remain unchanged and separate from the APK/source. The download must
include source links, file hashes and failures as well as passes. Reconstruct
the native engine from the distributed source/patches byte-for-byte, build both
Android ABIs, and verify signature, package contents and16KiB alignment.
