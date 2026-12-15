# Shared EUD host identity in test98

The readonly GameData host-name field at `0x006D0F78` now comes from the authoritative room host. This is a shared engine feature for any map reading that field; there are no map-name checks, trigger bypasses or special host strings.

The room protocol already sends a unique occupant ID 0 for the host. `RoomMatch` resolves that occupant's current player slot after each roster update, encodes the shared names through the existing 24-byte UTF-8 roster encoder, and hands that identity to the engine before preparation. JNI passes the actual host slot independently of the local player's slot. Moving the host to another slot or swapping two human slots therefore preserves the host identity on every device. Solo custom games use their actual human slot. Legacy native entry points without a lobby retain their documented lowest-occupied-human convention; production room games always pass the authoritative slot.

The engine records an exact 25-byte host buffer separately from the viewer-local recorder label and the 24-byte room title. The classic replay writer now puts that buffer at header offset 72, where it previously repeated the room title. Playback restores those exact bytes before running triggers and hashes the same shared bytes on every viewpoint. Replay-list metadata also reads the room title from offset 24, so fixing the host field cannot rename a replay to its host.

`host_name[25]` is followed immediately by `map_name[32]` in the original packed structure. The final aligned host read at `0x006D0F90` consequently contains one host byte and the first three map-title bytes. The adapter preserves that boundary instead of substituting zero padding. Only those three additionally exposed map bytes join the host's synchronization hash; the rest of the map-title field is outside this adapter's supported address range. Destructive bit-read sequences may temporarily shadow these readonly words and must restore them before a save or completed trigger pass.

## Save compatibility

New snapshots use schema 11 and save all 25 host bytes. The saved initial identity survives rewind, native replay checkpoints and resumed games, including a new lobby whose current host has a different profile name. This follows the existing immutable initial player-roster metadata: restoring a save must not silently change the EUD input the recorded game began with.

Schemas 1–10 did not store a canonical host name. Their newly exposed host field is initialized from the current session's authoritative lobby host before candidate decode. That value is shared by all peers; it is never guessed from the saved viewer-local `player_name`. The original host name cannot be recovered from those old snapshots. Saving again records the migrated identity in schema 11.

The existing candidate-first snapshot decoder remains atomic. Host bytes are bounded fixed-size data, not process pointers or an unbounded string. Ordinary non-EUD synchronization hashes remain unchanged.

## Evidence

The packed-layout source and pinned 1.16.1 executable proof are recorded in [the startup diagnosis](EUD_STARTUP_GUARDS97.md). `tests/run_eud_host98.py` exercises exact native replay-header bytes, the packed boundary, a host in slot 1 viewed from both human slots, Unicode bytes, readonly reader shadows, saved continuation, malformed-snapshot rejection and three replay viewpoints. It retains the earlier room-title, turn-length and virtual-clock tests.

`EudHost98Test` runs the actual Java room handshake and roster packets with 2, 3 and 8 peers, moves the host to slot 7, and tests UTF-8 boundaries, saved slot identity, a differently named rehost and missing-host rejection. These are host-process tests, not physical Android or radio tests.

`tests/run_eud_save98.py` retains the immutable test95/schema 8 and test96/schema 9 exporters and adds an immutable test97/schema 10 exporter. The test97 comparison projects the complete historical schema 10 saved state and compares 240 further simulation frames in both the ordinary two-player skirmish and EUD fixture before upgrading to schema 11. The retained test95/test96 ordinary fixtures are already-ended matches, so those checks prove migration and ended-state stability; their EUD fixtures advance 240 actual frames. The optional baseline-cache mode verifies all three immutable source trees, exporter sources, game inputs and exporter binary hashes before reuse, then exports their saves again; the test98 reader is still freshly compiled. The original executables/game archives are not bundled.

## Replay admission for protected CHKs

Replay admission now follows the native loader's effective `DIM ` and overlaid `MTXM` semantics. Every dimensions section must contain at least four bytes, and the final dimensions must be nonzero and no larger than 256 tiles per axis before allocation. Earlier zero or oversized values and extra padding are discarded as they are during live loading. A terrain section must exist; empty, short and odd-byte copies overlay the dimension-bounded, zero-initialized tile array. A declared section extending beyond the input remains an error. This fixes replaying a valid protected map whose initial dimensions are zero, without substituting map-specific values. The host runner also exercises 32 admission cases across ordinary and UMS rules, including invalid effective dimensions, short prefixes, missing sections and truncated payloads.
