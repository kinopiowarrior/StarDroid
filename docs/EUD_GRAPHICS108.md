# Classic sprite hit testing in test108

Test108 fixes two native pixel-hit-test errors used by unit selection: the first RLE opcode is now consumed when x=0, and continued literal runs advance past their color bytes. This applies to ordinary sprites and declared frames selected through EUD CImage writes. No new graphics-memory or allocation model is introduced.

The classic **x<=0 run-end convention** and **GRP-width/offset mirror formula** remain intact. Those historical conventions differ from ordinary zero-based raster occupancy, so tests use separate independent drawn-pixel and hit-test references. Transparent first opcodes (including an empty transparent opcode), literal payload bytes resembling run commands, repeat runs, palette index 0, clipping and mirrored coordinates have focused cases.

## Source evidence and a retained limit

The pinned classic 1.16.1 executable has SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Its hit routine at `004D4DD0` reads the first opcode before testing the remaining x coordinate. The literal branch at `004D4DF0` advances the source cursor by the literal count; the loop continues only for x>0. `tests/inspect_graphics_reference108.py` pins those instructions and the mirrored-coordinate caller.

A promising nonempty frame beyond the declared count was investigated and **not admitted**. Image 318 (`unit/thingy\NukeHit.grp`, SHA256 `b9338a69d7eec5eb7469f2cca137dff2ed023ca1a85e2aa88ca761161f409f89`) declares 26 frames. Its original bytes contain an undeclared frame 1792 header with data word 126209. Reading that word as a file offset can describe bounded pixels, but it is not the meaning used by the resident classic consumer.

The loader at `0047AEFC–0047AF21` relocates only the declared frame data words: it masks each word and adds the GRP allocation base. The undeclared frame 1792 word is not relocated. The hit consumer at `004D4DC7` directly dereferences its data word as a resident address, without adding the GRP base. Therefore original file bytes alone do not establish a valid pixel-data pointer for that undeclared header. The inspector reproduces this relocation algebra with a clearly illustrative base and records the negative classification; it does not claim knowledge of an actual allocation address or that every possible resident address would be invalid.

Nonempty undeclared frames remain excluded until their resident pointer provenance and accessible ranges can be modeled correctly. The existing test105 zero-height case remains supported: its rendering and hit paths exit before dereferencing the data word. Raw source identity, declared frame count, cache design, frame-reference API, saves and replay formats are unchanged.

## Verification

Run `python3 tests/run_eud_graphics108.py --data CORE_DIRECTORY --compile-lock LOCK_PATH`. The suite compares the real palette compositor with an independent raw raster model, and the actual image/unit click consumers with a pinned classic hit model. It also selects declared Marine frames through EUD writes, checks public save/restore pixels and state, and verifies that an unsupported nonempty NukeHit frame is rejected without canonical mutation. Unchanged test105 frame, zero-height, invalid-save, source-identity, saved-continuation and replay checks are retained.

The runner records its complete native source closure, compile/execution commands, binary hash and fixture hashes. It generates an adapter containing unchanged historical 105 helpers before their standalone main; historical source files are not edited. It reuses the original CC0 test105 fixtures and adds no positive map. Private GRP assets and the reference executable are not bundled.

Run `python3 tests/inspect_graphics_reference108.py --reference CLASSIC_EXE --asset NUKEHIT_GRP --report REPORT_JSON` to reproduce the static evidence. This does not execute retail. Original community-map playthroughs and physical Android input/rendering remain separate validation gates.
