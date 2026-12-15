# Mutable flight repulsion in test102

The `0x006D5CD8` flight-repulsion pointer exposes a bounded, mutable virtual allocation at `0x76000000`. Writes to active map cells change the native air-unit repulsion grid immediately. The adapter translates retail's fixed 171-byte row stride into the engine's compact map-width stride; native movement, increments, and decrements use that same backing store.

The requested retail grid is 171 × 171 = `0x7239` bytes. Test102 models an eight-byte-rounded `0x7240` allocation, so the final two DWORDs (`0x76007238` and `0x7600723C`) are valid. This follows the pinned portable Squall `SMemAlloc` contract, which rounds to eight bytes before zero allocation. It is **not proof of retail Storm.dll's padding**; that DLL was not supplied or executed. The reference EXE was inspected statically only.

All admitted bytes have real backing. Active cells reside only in `state::repulse_field`; nonzero bytes outside the active map rectangle, including the seven allocator-padding bytes, reside in `eud_state95::repulse_unused_words102`. Sparse words never duplicate active bytes. Zero sparse words are erased. Masked DWORD writes preserve neighboring bytes and uint32 trigger arithmetic, while native increment/decrement retains its byte saturation at 255/0. Pointer replacement and writes beyond the allocation remain unsupported.

## Persistence and synchronization

Schema15 serializes `repulse_unused_words102` with a maximum of `0x7240 / 4` entries; older schemas restore it empty. Native grid and each unit's repulsion state already have save fields. Both save and restored-state validation call `eud102_validate_repulse102()`:

- Native dimensions must match `(map_width + 47) / 48` and `(map_height + 47) / 48`, each within 1–171, with an exactly sized compact grid.
- Every sparse key must be a complete aligned DWORD inside the modeled allocation.
- Every sparse value must be nonzero, contain no active-cell bits, and exist only in an initialized EUD game.

EUD synchronization hashes include the compact grid, sorted sparse words, and live-unit repulsion flags, direction, and cell index. Ordinary non-EUD hashes are unchanged. Cross-version net hashes are not a migration comparison: build101 saves migrate through schema14 world projections and simulation state; exact replays belong to their exact engine build.

## Verification

`tests/inspect_repulse102.py` checks 25 pinned witnesses: the supplied 1.16.1 EXE's allocation size, pointer, stride, native byte increment/decrement and movement consumer, plus the Squall allocator source hashes and rounding contract. The EXE is never run.

`tests/create_eud_repulse102.py` creates an original CC0 two-human-slot fixture, `eud-repulse-grid102.scx`, whose triggers clear the complete rounded allocation and write active, unused, and padding bytes. It contains no borrowed original-map triggers. `tests/run_eud_repulse102.py` tests every DWORD, masked byte writes, malformed state rejection, actual native movement, save/restore, both timing profiles, and equal-input network viewpoints. The first frozen test102 pass completed 38,123 checks, 768 save-continuation frames, and 1,440 exact replay frames. Current receipts are in `validation/eud-repulse102.json`; diagnostic development receipts are not release receipts.

`tests/run_eud_archive102.py` retains the archive-list/resource regression scenarios and updates only the former read-only repulsion expectations and the new allocation boundary. The original build101 fixture bytes and historical tests remain unchanged.

## Original-map limits

An isolated diagnostic run of the unmodified Binggeul Turret Defense 1.5.5 map advances beyond the previous last-DWORD repulsion failure and reaches a later wireframe GRP validation failure. This is evidence that the concrete repulsion blocker moved, not evidence that the whole map now works. Universe's out-of-range Wait is behind a graphics-layout guard; the engine does not discard it or invent a safe result. See [the GRP investigation](EUD_GRP_INVESTIGATION102.md) for the exact next blockers and primary-source comparison.

## References

- Supplied StarCraft 1.16.1 EXE SHA256: `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`.
- [Squall Memory.cpp, pinned commit](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.cpp).
- [Squall Memory.hpp, pinned commit](https://github.com/whoahq/squall/blob/fb2c3ddaaf0a5c8dc2ad67489d16e36d1118de35/storm/Memory.hpp).

The primary-source witnesses and source/input hashes are recorded by `validation/eud-repulse-reference102.json`. These are host-native tests, not a physical Android test.
