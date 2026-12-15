# GitHub tooling research for EUD compatibility (test101)

Reviewed through the connected GitHub source tools on 2026-10-31 (Tokyo; 2026-10-30 UTC). Repositories,
source files and licenses were pinned by commit. These projects provide map
producers and engine reference material; none is a drop-in EUD emulator.

## Ranked practical uses

| Priority | Project and pinned commit | Useful contribution | Action / limit |
|---|---|---|---|
|1|[eudplib](https://github.com/armoha/eudplib/tree/979f2fb4e8ffa4ec62e5872bddc4c0b36ae006cf), MIT|Real compiler output shapes, compact jump tables, typed CUnit members, relocation and control-flow tests|Added audited serializer conformance scenes at 593,594 and 4096 entries. Extend with pinned switch/relocation/variable-layout fixtures when a real map exposes a gap.|
|2|[teippi](https://github.com/neivv/teippi/tree/05c006c2f74ad11285c39d37135aed03d1fb8806), MIT|Classic engine fields plus their actual consumers, unit/image/terrain behavior|Implemented the verified 96-byte unit-ramp and 12-byte minimap tables, with renderer effects, bounded neighboring reads and exact save/replay validation. Continue checking other fields against actual consumers and classic executable evidence.|
|3|[eud-book](https://github.com/armoha/eud-book/tree/fb21c468f412ec41a61ec0b5b920516efae7eaaa), no project license located|Address index, field width/count, expected map usage|Use as a discovery index, corroborate with consumers. No code/text vendored from it.|
|4|[euddraft](https://github.com/armoha/euddraft/tree/50ed1bc2177777273b60f03f53971e450b0db82d), MIT plus bundled notices|Payload injection, freeze/protected MPQ layouts, historical unlimiter behavior|Useful producer fixtures and protected-map experiments. Current fork targets Remastered; historical upstream is needed for 1.16.1-specific output.|
|5|[BWAPI](https://github.com/bwapi/bwapi/tree/d727fed68558c506163048ea889131d8cbb33915), LGPL-3.0|CUnit/CSprite/BWGame structs and classic address references|Continue facts/layout cross-checks already used by test100. Do not copy its library into the app merely to obtain constants.|
|6|[StormLib](https://github.com/ladislav-zezula/StormLib/tree/116135c27e8c0dcf8ea0a0c549a6d737ce10fc73), MIT plus codec notices|Independent MPQ archive interpretation, compression order, protected-file behavior|Useful extraction oracle. Existing bounded puff/PKWARE implementation already covers the test100 zlib gap. Modern TMPQArchive is not the classic Storm.dll object layout.|
|7|[aise](https://github.com/neivv/aise/tree/da4fed681dc09bda7a21c0051f60cdad98cc7226), Apache-2.0|AI requirements and behavior reference|Already used for requirements evidence. Audit particular missing behaviors; whole-plugin adoption does not supply a game engine.|
|8|[EUD Editor 3](https://github.com/Buizz/EUD-Editor-3/tree/8994429745a16992753a81cd3301d90941b3e458), MIT|Map-authoring workflows and reproducible producer examples|A Remastered authoring tool; lower priority than compact eudplib fixtures for runtime work.|

The epScript compiler lives in eudplib's `src/epscript`; editor extensions and
language servers do not add runtime support. The `SCMemory` repositories found
in this search were unrelated semantic-memory tools, so none was adopted.
[GPTP](https://github.com/BoomerangAide/GPTP/tree/ce321f0fa83174aee741b91f1b2eaec30300773e)
remains useful as a callback/layout reference already used by test100, but no
project license was located during this review, so no code was copied.

## New producer fixture

`tests/fixtures/eudplib101/jumptable.py` and its MIT license are unchanged
upstream files. The generator verifies SHA-256 and extracts only the audited
`EUDJumpBuffer.WritePayload` function AST. It executes that function against
integer target addresses and a bounded byte sink. It does not import the module,
run registration callbacks, install eudplib, run its build hooks, or execute a
downloaded compiler binary.

The serializer emits skipped trigger nodes with the next pointer at entry+0
and `TF_COMPLETE` at entry+2372. Node addresses are entry−4. Stride4 permits at
most 593 entries; stride 8 avoids the overlapping next-pointer/flag slots at 594
and beyond. The three original scenes exercise the 593/594 boundary and a 4096
entry table. A deliberately invalid 594-entry stride 4 emission is rejected.

The native harness executes every entry through a self-modifying dispatcher,
updates branch counters and visible resources, mutates the first target for
later passes, verifies every next pointer and skip flag, restores a saved game,
and compares 120 replay frames per scene. This is executable producer-layout
conformance, not just a byte comparison. It is not a claim that every construct
or Remastered address emitted by modern eudplib is supported.

Run with:

```sh
python3 tests/run_eud_producer101.py --data /path/to/classic-game-data
```

The receipt is `validation/eud-producer101.json`; it records generator commands,
fixture hashes, source hashes, binary hash, original-data hashes and full logs.
The final frozen test101 gate passed 85,150 checks and 360 exact replay frames.
All source files, original data and generated fixtures stayed unchanged during
the run. These producer layouts needed no VM change: the existing generic
trigger dispatcher already executed their compact nodes, live table mutation
and skip flags correctly.

## Confirmed classic minimap field

[teippi src/offsets.h](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/offsets.h)
declares `player_minimap_color` at 0x00581DD6 with 12 byte entries. Its
[src/sprite.cpp](https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/sprite.cpp)
reads the entry indexed by sprite player and passes that palette index to
DrawMinimapDot in player-color mode. The independently pinned
[EUD Book entry](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/MinimapColorTable.md)
agrees on address, width and count. This is distinct from team membership or
leaderboard ordering. A masked write at 0x581DDB affects player 5's minimap color.

The resulting generic unit/minimap adapter and boundary contracts are described
in `docs/EUD_MINIMAP101.md`. Its final frozen gate passed 260,062 checks,
including actual sprite and minimap pixels, all 108 mutable bytes, saved
continuation and 120 exact replay frames. No map-specific branch was added.

## Existing references and remaining boundaries

Test100 already references EUD Book, BWAPI, GPTP, teippi, historical euddraft,
eudplib and aise in its field/callback documentation. Its MPQ zlib fix already
vendors MarkAdler puff with provenance and license. This review does not count
those as newly implemented features or add redundant runtime dependencies.

Classic Storm open-archive ordering requires classic evidence. Squall's
StormLib shim and StormLib's dummy import-library `storm.cpp` do not establish
classic search direction. The archive101 work separately identified primary
[MPQDraft documentation](https://github.com/milestone-dev/MPQDraft/blob/30d430753a66ddaccd0dae51d0ca5755147f70cf/MPQDraft/DLL/MPQDraftDLL.h)
and the matching
[TrigEditPlus loader](https://github.com/phu54321/TrigEditPlus/blob/f5c342421305f9eae5be7de718a43a317f075fed/Package/lua/scmloader.lua). TrigEditPlus only
has Lua/Scintilla dependency notices in its pinned tree; no project license was
located, so its loader is behavior evidence only.

Full x86 plugins, arbitrary native calls, all SC:R-specific extensions and all
compiler outputs remain outside what these focused fixtures establish. The
compatibility runtime must model each verified field and side effect and keep
save/replay/network state deterministic; a compiler cannot replace that work.
