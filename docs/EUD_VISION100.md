# EUD vision flags in test100

Test100 adds live read/write support for the parasite byte at `CUnit+0x121` and the optical-flare byte at `CUnit+0x123`. Both are eight-player bitmasks. Previously parasite writes were only accepted as temporary subtract/restore reads, and the blindness read collapsed every nonzero mask to `1`. The adapter now preserves all eight bits and lets normal sight, detection, restoration and unit-state serialization consume those fields.

These are raw data writes. They do not cast a spell, create its hit animation, play its sound, or force an early terrain-visibility refresh. The simulation uses its normal update schedule. Masked writes preserve the adjacent irradiate-owner and cycle-counter bytes. A typed write changing either unsupported neighbor fails before changing either supported mask.

The trigger VM retains legacy subtractive readers of the packed `+0x120` DWORD. A valid mask write reaches the typed adapter first when no read shadow is active. A write that also changes unsupported neighboring bytes uses the existing read shadow and must restore the original DWORD before the trigger pass ends. An active shadow stays shadowed until restored. This preserves earlier subtract/read/add programs without allowing persistent changes to unsupported fields or partial mask commits.

Two existing vision consumers also now match the supplied 1.16.1 executable:

- A visibility mask above `0xFF`, treated as unsigned, returns before any sight-table lookup. High player bits are not truncated into a different reveal mask.
- A neutral owner contributes no owner shared-vision mask. Parasited neutral units still reveal to parasite participants and those participants' shared-vision allies.

The EUD multiplayer hash includes parasite, blindness and detected-player flags so a mismatch is detected before a later terrain update. Existing saved fields already preserve these values; no additional saved-state fields were introduced. Cross-engine multiplayer hashes are not an old-save compatibility criterion. Test100 recordings use test100 hashes and engine identity.

## Evidence and verification

`tests/inspect_vision_reference100.py` checks 15 instruction witnesses plus all 12 initial sight-table records against the pinned uploaded 1.16.1 executable. It never executes that file. Witnesses include the optical-flare bitwise OR, parasite bitwise OR, restoration clears, sight and detector blindness checks, neutral-player handling, the shared-mask loop, and the unsigned reveal-mask early return.

`tests/run_eud_vision100.py` runs original ordinary and EUD fixtures. The focused checks cover every byte mask, independent masked updates, unchanged neighboring bytes, rejected mixed writes, subtract/restore compatibility, native sight and detection, ordinary spell/restoration behavior, neutral owners P9–P12, all valid reveal masks, invalid masks, and the retained sight boundary. The authored EUD fixture changes and clears vision flags while ordinary units move. It verifies scheduled terrain visibility, preserved explored terrain, saved continuation and exact replay from solo and multiplayer viewpoints under both timing profiles.

The final frozen-source run passed **13,510 checks**, four timing/session combinations, **1,440 saved-continuation frames**, and **2,880 exact replay viewpoint frames**. The receipt is `validation/eud-vision100.json`; all recorded production and test-source hashes matched the final inputs.

The regression generator is original CC0 work. `vision100-eud.scx` can be included in the separate map download. Some boundary and atomicity checks are harness-driven rather than player-facing map actions.

## Sight ranges above 11 remain unresolved

The God Tower 4/5 blocker described in `EUD_VISION_BOUNDARY99.md` remains. This update does not clamp or expand sight ranges and does not ignore invalid DAT writes. A valid visibility mask still reports an unsupported consumed range outside 0–11. The guard above only reproduces an independently verified early return for invalid visibility masks; it does not bypass the God Tower failure, whose mask is valid.

The [EUD Book sight-range entry](https://github.com/armoha/eud-book/blob/master/src/offsets/Units.dat-SightRange.md), consulted during this update, identifies the field as simple SC:R data and documents 0–11 as its usable range. It provides no larger-radius or ignored-write modern behavior to implement. The static retail witnesses remain the basis for the code; no claim is made about an unobserved modern adapter, a complete original-map playthrough, or physical Android execution.
