# Single Dark Defense — authored control and text validation

The supplied [EUD]_Single Dark Defense.scx is byte-identical to the original already present in the test corpus, H2Gp9yz6-EUD Single Dark Defense.scx. Its SHA-256 is 0d9161c4ff25fd6a6e85fc4455518af43ff9be72be4b82b8853eb8dcecf5d60d. It remains one original map. The earlier bounded movement, save, and replay profile did not prove that the map's actual briefing and screen text were visible.

The map contains a valid 25,851-byte classic STR table followed by a one-byte STR protection marker. The test105 native loader kept decoded strings from the first table but replaced the raw EUD string allocation with the last marker. The Android scenario reader selected that same short final copy. A minimum-header admission check preserves the actual table without changing the archive.

The original briefing uses MBRF action 3, string 111: its 143 raw bytes include the authored colors, CRLF line endings, title, instructions, and author credit. The raw string SHA-256 is 5cb96ff17c88b916e824ac1b8f1a60858d1fc2dd3c3305f2d1886a5b2ab2337c.

## Meaningful original-map scenario

[tests/native_eud_single_dark106.cpp](../tests/native_eud_single_dark106.cpp) supplies only ordinary native Select, Move, and Insert key commands. It does not write map variables, units, trigger actions, strings, or memory.

| Phase | Input and required authored response |
| --- | --- |
| Startup | String 102 instructions and string 108 chooser labels must appear in the native visible-text view. |
| Defense mode | At frame 192, move the original civilian from location 49 into location 51. Original trigger 10 must display string 110 and create the map's shop/wave choosers. |
| First wave | At frame 384, move the original wave civilian from location 48 into location 47. Original trigger 346 must display string 528, create all nineteen batches of nine SCVs, and increment player 1's death counter 179 to 1. |
| Price list | Press Insert at frame 600 and release it at frame 632. The original key trigger must display string 99; released input must clear. |
| Causality | One separate run omits the first chooser move; another omits the wave move. Neither may create a first wave. |
| Persistence | Save at frame 800 and resume through 1280, comparing exact sync state and visible text every frame, plus the complete final world. |
| Replay | Compare all 1,800 replay frames against the live run's exact sync state and visible text, plus the complete final world. |

The harness first reads original trigger 346 and verifies its nineteen Create Unit actions at action slots 2, 5, …, 56, each creating nine SCVs. It requires all 171 distinct units to appear during the live run.\n\nThe scenario must remain nonterminal on every live frame. The acceptance runner requires all four Classic/Modern × solo/multiplayer cases and actual engine version 106. A subset, a build-only invocation, or an older-engine diagnostic cannot produce a release pass.

Native text-view evidence is distinct from Android glyph visibility. The text renderer tests exercise the real Java text layout and imported font pixels separately; this native scenario emits its actual EUD96 wire snapshots for those checks.

## Final test106 result

All four cases pass on actual engine 106. The complete 494-file native/test source receipt matches the integrated test106 source without differences.

| Timing and lobby | Start caption | Wave caption | Price list | Distinct first-wave SCVs |
| --- | ---: | ---: | ---: | ---: |
| Classic, multiplayer | frame 230 | frame 413 | frame 601 | 171 |
| Classic, solo | frame 211 | frame 411 | frame 601 | 171 |
| Modern, multiplayer | frame 230 | frame 413 | frame 601 | 171 |
| Modern, solo | frame 211 | frame 411 | frame 601 | 171 |

Each case passes 11,464 checks, including both omitted-input controls, nonterminal live behavior, 1,800 exact replay frames, and 480 save-continuation frames. The unique created-unit count is checked against the original action records, rather than inferred from a peak count.

## Broader text inventory

The read-only inventory examines all 28 original maps through the production MPQ reader. Single Dark Defense is the only one with a trailing STR copy shorter than its minimum header. Three other protected originals deliberately declare 65,535 strings while containing fewer offsets; their existing bounded offset handling must remain intact.

The original Korean Zombie Invasion and Bounce Ball maps contain 157 distinct visible text references with high classic DWORD operands whose low WORD resolves to authored strings. The static inventory identifies those references; the retail operand-width investigation establishes the consumer rule. Wide STRx indexes remain a separate namespace.

There are 913 distinct statically referenced strings across 14 originals that fail strict UTF-8, decode as strict CP949, and contain Hangul. This is encoding evidence, not a claim that every referenced trigger executes. Single Dark Defense includes 428 such references despite having English metadata. [tests/inspect_text_encoding106.py](../tests/inspect_text_encoding106.py) examines semantic references rather than interpreting compiled binary payloads as prose.

## Reproduction

Prepare native sources, then run with caller-owned core archives and the unchanged original map:

    python3 tests/run_eud_single_dark106.py \
      --data /path/to/core-1161 \
      --map '/path/to/[EUD]_Single Dark Defense.scx' \
      --compile-lock /path/to/shared-compile106.lock

The resulting [validation/eud-single-dark106.json](../validation/eud-single-dark106.json) records the exact current native source closure, original input hashes, executable hash, all four cases, input-counterfactual observations, visible-text snapshots, and limitations.

This proves the complete first-wave spawn sequence and its bounded controls, not a winning map playthrough or a physical Android/multi-phone run.
