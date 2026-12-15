# EUD snapshot compatibility, build 97

Build 97 writes portable save schema 10 and reads schemas1–9. New fields are serialized as bounded values and stable unit identities, never native pointers or renderer caches. Complete candidate validation precedes live-world mutation.

| State | Schema10 representation | Older-save migration |
|---|---|---|
| Terrain edits | Sorted sparse CV5/VX4/VR4 word map, maximum 262144 words | Empty overlay; original imported terrain |
| Stock button bodies | Existing sparse button map expanded to 3566 aligned words | Schemas8/9 retain their 750-word metadata-only domain |
| Scripted defence | Eight flags and owner/region records, assigned unit IDs, training records and up to 40 pending requests per region | Validate old projected town quotas first; retain explicit floors/composition lists and clear new region reservations |
| Emergency expansion | Eight raw 16-bit callback destinations; current AI source bounds are checked when invoked | Disabled callbacks |
| Resource guards | Up to 249 records per owner with target, assigned/producing unit IDs, wake time and loss count | Empty registrations |
| World brightness | A raw 32-bit word; renderer consumes the low byte | Original level 31 |
| Frame intervals | Seven raw unsigned 32-bit values | Original167/111/83/67/56/48/42 intervals |
| Portrait initialization | Two words containing three 16-bit IDs and zero alignment padding | Verified original IDs 38/17/60 |
| Technology flag baseline | A canonical legacy-decoder marker | Older EUD saves retain the original interleaved 44-word decode; new 97 games use the correct two 44-byte columns |

Defence compositions in old saves cannot reconstruct a script that previously cleared every list, because build 96 never recorded that history. Migration enables scripted defence where an old composition remains; subsequent add/clear instructions establish the explicit state. The existing town floor remains available for guard, skirmish and older unclassified reservations. Region scheduling uses the native controller rather than claiming exact retail AI timing.

The separately EUD-readable initial player roster is already in the snapshot and now participates in synchronization. The initial room title hashes its exact 24-byte padded prefix, matching replay metadata even when the live string is longer.

The technology marker also survives framezero saves and VM initialization. On restore, original per-map DAT tables are restored first, the old flag decode is applied when requested, then saved sparse DAT edits are applied. The immutable imported files and global tables never change. New schema 10 snapshots can rewind between original 97 and migrated old-game defaults.

An existing restore defect is also fixed: optional worker, building, resource and powerup payloads were decoded using DAT flags from the discarded future. All four cases reproduced invalid saved references or data. The decoder now resolves layout flags from the original per-map baseline plus candidate saved overlays, without touching live DAT. Serialization also checks intrusive-list pointers and repeated nodes before following links, so an invalid EUD layout or cyclic list produces a save error instead of a crash or unbounded traversal. Focused tests restore in both directions with properly initialized native units; the full save suite retains the regression.

Terrain validation checks original file extents, CV5 field eligibility and megatile references, and VX4 minitile references. Successful restore invalidates the derived renderer image copy; rejected candidates cannot change live terrain or decoded images. Stock-button caches are derived from complete sparse-map contents, so a rewind cannot retain future button bytes.

AI guard validation preserves stale generation-qualified IDs between native and AI ticks, including the final unit slot. It rejects duplicate or cross-manager reservations, invalid coordinates, type IDs and unbounded lists before commit. Saved type classifications are not checked against discarded future DAT; current classification is checked when scheduling.

Raw startup sight ranges and image script IDs remain exact in saves. Unsupported values fail when the native vision or script consumer uses them. Raw frame-interval words are also exact; only the host pacing boundary clamps them to a positive signed duration. The existing logical text clock remains unchanged.

`tests/run_eud_save97.py` freshly builds independent unchanged 95 and unchanged 96 exporters plus the 97 reader. It verifies schema 8 continuation, schema 9 ordinary/EUD migration, framezero migration, raw portrait/brightness defaults, all 44 original 96 technology flag values, and 240-frame canonical world traces. The schema 9 diagnostic projection reconstructs old town quotas on copies only, to distinguish the intentional new AI representation from world drift. New tests cover field-by-field synchronization hashes for terrain, AI regions/guards/panic, speed, brightness, portraits, initial roster and room title, exact rewind, malformed-state rejection before mutation, raw-state validation on use, retained 8 MiB EUD memory and 192-frame replay.

Host simulation tests use caller-owned game archives. They do not claim physical Android verification or universal EUD compatibility.
