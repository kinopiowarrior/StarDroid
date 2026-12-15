# Extended native sight — test103

The native visibility tables now cover sight values **0–32**, including the
value 12 reached by God Tower Defense 4/5 in test102. This extends the actual
terrain-reveal consumer. The EUD Units.dat byte at `0x00663238 + unitId` is still
preserved exactly; unsupported values 33–255 are rejected when consumed, not
silently clamped or admitted as successful vision.

Both the generated mask tables and the temporary ground-vision propagation
buffer use the same maximum. This is necessary: increasing only the accepted
range would index missing tables or overflow the old 25 × 25 buffer. The existing
mask generation, terrain-height propagation, flying-unit traversal, blindness,
parasite/shared-vision handling, and legacy 0–11 behavior are retained. The
extension is bounded at 32 to avoid preallocating all 256 byte-valued ranges.
Tables are rebuilt for each map width, and use owned vectors with normal
lifetime management. The existing DAT save mechanism already stores authored
sight bytes; the additional tables are derived immutable map data.

## Primary reference

The pinned GPTP `ExtendSightLimit.h` expands its sight-table array and initializes
each range with width/height `2 × range + 3` and a 3 × 3 inner mask, then calls the
native generator with the map width. GPTP's `sight_range.cpp` explicitly identifies
11 as the unextended limit. These establish the extension mechanism; they do
not establish Remastered parity or prove the original God Tower maps finish.

- [GPTP extension](https://github.com/SCMapsAndMods/general-plugin-template-project/blob/14d68e5eac84c2f3085ac25a7fff31a07ea387f6/GPTP/src/SCBW/ExtendSightLimit.h)
- [GPTP unit sight consumer](https://github.com/SCMapsAndMods/general-plugin-template-project/blob/14d68e5eac84c2f3085ac25a7fff31a07ea387f6/GPTP/src/hooks/unit_stats/sight_range.cpp)

No GPTP executable patching code was copied into production. StarDroid extends
its existing portable OpenBW mask generator; it does not execute map-authored
Windows code or infer that every out-of-range value is a valid range.

## Verification

`python3 tests/run_eud_sight103.py` compiles the production header with AddressSanitizer
and runs an asset-free native terrain fixture. Leak detection is disabled because
the execution host uses ptrace; memory-bounds checks remain enabled. It compares every visible/explored
byte against the unchanged test102 consumer over 3,456 combinations of original
ranges, masks, terrain patterns, air/ground modes, center/edge/corner positions.
Additional assertions cover range12/32 terrain reveal, real EUD DAT writes through
normal unit vision, blindness, parasite allies, tall terrain barriers, tiny maps,
invalid masks/ranges, and regenerating tables at a different map width.

The machine-readable result is `validation/eud-sight103.json`. This is a native
behavior regression; original map runs and physical Android testing are separate.
No complete original-map playthrough is claimed by this result.

The frozen-source game-data regression also passed in
`validation/eud-vision103.json`: 178,779 assertions (including image-modifier16 pixel checks), 2,880 saved-continuation frames,
and 5,760 replay frames. It retains the earlier parasite/blindness cases and adds
`vision103-eud-sight12.scx`, with authored range12 tested in Classic and Modern,
solo and deterministic network sessions. Source and original game-data hashes
remained unchanged during the run. The fixture generator is
`tests/create_eud_vision103.py`; run with `tests/run_eud_vision103.py --data DATA`.

An intermediate test103 corpus confirmed that the unchanged original God Tower
maps passed their former sight12 boundary and then exposed image modifier16.
That renderer operation is separately implemented in
[EUD_HALLUCINATION103.md](EUD_HALLUCINATION103.md). Final original-map status
belongs to the final corpus reports, not the intermediate diagnosis or this
focused sight regression.

The final Modern checks reach frame557 in God Tower4 and558 in God Tower5,
past both sight12 and image-modifier16. Both then fail the harness's requirement
that a normal movement command move its selected authored co-op unit. No later
unsupported-memory/render exception was observed in those bounded checks, but
authored controls are not demonstrated and neither run counts as a playable
compatibility pass. The original map and test-binary hashes remained unchanged.
