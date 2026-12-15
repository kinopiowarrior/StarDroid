# Bounded eudplib64 wireframe compatibility

Test109 adds an explicit **64-bit wireframes** EUD option. The default remains
classic. The option is shared by all participants and retained in schema19 saves
and native replays; it contributes to the simulation hash independently of timing
and recoverable-error options.

This is a bounded virtual resource ABI for eudplib's `InitialWireframe` and
`SetWirefram`/`SetGrpwire`/`SetTranwire` operations. It is not a claim to emulate the
complete native Remastered graphics layout or arbitrary 64-bit pointers.

## Resource and consumer contract

The three immutable caller-owned GRPs still define asset identity. With bit1 of
`options109` enabled, the virtual allocations expose their genuine geometry in
12-byte descriptors: four geometry bytes, a four-byte resource-relative pixel
offset, and a zero high word. The real compressed pixel body moves by four bytes
per frame. Offsets are derived from those imported descriptors and that exact
relocation, not invented pixel data or a special read of the detector address.

The map's `InitialWireframe` then copies its compact eight-byte metadata table to
each allocation plus four bytes. Subsequent setters edit those compact entries.
The bounded decoder and the real single, group, and cargo wireframe UI consumers
read the same canonical overlay bytes and relocated pixel body. An untouched
allocation continues rendering its imported frames. Pixel-only edits invalidate
all dependent frames in that allocation; profile changes and save restores clear
presentation caches. Derived resources never enter asset signatures or snapshots.

The actual unchanged Universe2.053 map embeds all three complete eudplib64 tables.
The strict native run reaches and copies all of them: 1832 bytes for wirefram,
1056 for grpwire, and 856 for tranwire, yielding 897 changed aligned words. All 465
frames decode to the original imported geometry and compressed pixels after those
copies, without raster fallback. The map's original guard is executed normally.

The public eudplib source establishes the detector, compact copies, and setter
contract. It does **not** establish a universal native 12-to-8 descriptor transition;
its own detector documentation warns about custom-wireframe graphical glitches.
The opt-in bridge deliberately promises the explicit resource contract above.
Arbitrary edits to uninitialized expanded descriptors are outside this contract.
Partial headers are interpreted only as compact entries. Their bytes remain exact;
invalid requested rasters use the existing bounded fallback and diagnostic counter.

## AI index staging encountered after graphics initialization

Universe replaces the AI bytecode and first 12 index records, leaving three zero
bytes followed by an old nonzero byte at the intended tail. The complete DWORD is
not a sentinel. The existing bounded scan finds the real DWORD-zero terminator
later in the same imported allocation; the intermediate unused records contain
invalid PCs.

The caller-owned verified 1.16.1 lookup at `0045B170` compares the requested ID before
reading its PC. Test109 follows that consumer ordering: the whole index still
requires bounded records and a DWORD-zero terminator, while entry points are
validated when their ID is selected. The native interpreter already rejects an
invalid selected PC and bounds every operand read. Unused invalid PCs therefore
no longer abort unrelated valid scripts at the end of a trigger pass. No bytes,
IDs, sentinel rules, or map actions are repaired or skipped.

## AI debug output

The next actual Universe instruction was opcode 39, `debug`, with the inline
message “Terran AI Created By tlqnfjd123”. Test109 reads its bounded WORD
destination and NUL message, emits visible text, and branches to the requested
code. The verified retail dispatch and printer establish the sender name prefix,
color 7 for the sender’s own view and 2 for other views, a 7000 ms lifetime, and
no chat-recipient mask. All selectable EUD views retain these canonical lines
through save/replay. Ordinary non-EUD games use the existing local message log;
its display duration is not claimed to match the canonical EUD7000 ms lifetime.
As in the classic handler, the inline text comes from the
classic AIScript source even when the instruction executes in BWScript. Invalid
destinations or unterminated messages stop the selected thread explicitly.

## Recycled unit state

The first original-map continuation test exposed four differing worker fields
after restoring frame240 and advancing to720. They were shield-construction
rates retained from earlier shielded buildings in the same unit slots. Live
units already saved this field, but free slots did not; loading cleared it before
a later worker reused the slot. The existing multiplayer checksum also omitted
this field.

Schema19 now preserves this one dormant field in free CUnit slots, and the
checksum covers its live, dead, and free values. Older schemas default omitted
free rates to zero. An explicit member initializer defines the initial value on
new object construction; recycling preserves the existing rate. This addresses
the demonstrated omission without clearing all reused-unit memory. A focused
regression creates and destroys a Pylon, reuses that same freed slot for an SCV,
and compares its real EUD memory, hashes and saved continuation.

## Reproducible validation

`tests/run_eud_wireframe109.py` builds a source-bound native executable. Its
original CC0 trigger fixture copies complete metadata, performs all three row
substitutions through actual EUD actions, restores them, and checks native pixels,
immutable assets, profile cache changes, exact overlays, malformed bounds, saves,
continuation and replay. Header metadata is exported locally from caller-owned
assets; game artwork is not distributed. It also checks valid AI IDs before and
after unused invalid records, rejection of selected invalid entries, and bounded
truncated/unterminated indices.

With `--universe`, the same executable runs the unchanged original archive in
strict mode with only the wireframe option enabled, records ordinary commands,
checks native selection rendering, and compares save continuation and replay.
Measured results and their exact source/input hashes live in the generated report.
A bounded run is not a complete map playthrough or a physical Android test.

## Primary references

- [eudplib wireframe.py,979f2fb4](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wireframe.py)
- [eudplib wiredata.py,979f2fb4](https://github.com/armoha/eudplib/blob/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf/src/eudplib/eudlib/wireframe/wiredata.py)
- [Prior immutable executable provenance](EUD_RETAIL_PROBES96.md); new narrow AI lookup witness in `tests/eud_universe109_references.json`.

No implementation was copied from GPL reverse-engineering projects. Reference
executables are inspected only. Caller-owned artwork and the original Universe
map are not embedded in these fixtures, the source archive or the APK. The
unchanged original map remains in the separate compatibility map pack.
