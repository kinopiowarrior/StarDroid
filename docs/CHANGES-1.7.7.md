# StarDroid 1.7.7

Android version code 139. Install over 1.7.6; imports, settings and saves remain.

Multiplayer now distinguishes three errors that previously shared one message:

- Different installed core archives: name each differing MPQ when both devices
  provide the new diagnostics.
- Matching core files but different starting or restored game state: report a
  game-state mismatch instead of incorrectly asking for another data import.
- Unexpected map-transfer/readiness messages: report a protocol error.

The error dialog includes Diagnostics. Its copyable report lists the size and
SHA-256 fingerprint of STARDAT.MPQ, BROODAT.MPQ and patch_rt.mpq, plus the last
connection problem. Long error details now reach the other device without the
previous short-name truncation. A host with several players records which peer
failed while keeping the remaining room open.

The existing exact-byte compatibility check stays in place. Matching patch
version labels alone do not prove identical archives. Language editions,
modified or repacked archives can differ. The optional Remastered pack is not
part of the core-file comparison; Classic and Remastered players can share a
match with matching core data.

Fingerprints use a bounded streaming buffer and are reused until imported
archives reopen. Ordinary rendering and repeated lobby edits do not rehash the
files. Diagnostic metadata is optional and never overrides the native checks.

Engine/replay137, Nearby137, Room87 and save schema22 are unchanged. Versions
1.7.5 and 1.7.6 remain compatible; install 1.7.7 on both devices for specific file
names. No physical Android multiplayer test is claimed. Host tests cover
handshakes, error propagation, file changes, cache invalidation, and mixed
Classic/HD rendering without changing synchronized game state.
