# Test104 original-map QA

Status: final test104 corpus complete. Every one of the 68 passing test103 modes
remains passing. The independent Keys solo mode adds one passing mode in each
timing profile; required multiplayer failures remain recorded.

| Timing profile | Original maps | Full bounded profiles | Passing modes | Human viewpoints | Exact replay frames |
| --- | ---: | ---: | ---: | ---: | ---: |
| Classic | 28 | 18 | 54 | 94 | 88,830 |
| Modern | 12 | 5 | 16 | 24 | 24,576 |
| Combined modes | 28 distinct | 19 distinct maps pass at least one profile | 70 | 118 | 113,406 |

The timing sets overlap. The combined row does not claim 23 different passing
maps. All 89 scheduled process modes completed, including the retained failures.
The [combined verification receipt](../validation/eud-corpus-summary104.json)
checks current source, binary, original input, driver and retained log hashes,
and compares the passing modes directly with the completed test103 reports.

The test104 runners preserve the 28 unchanged originals and the 12-map Modern
subset used for test103. The baseline manifest is regenerated from the completed
test103 reports, with their hashes retained: 53 Classic and 15 Modern passing
modes are preserved. Historical test103 tests and evidence are unchanged.

The native harness requires replay engine104 at compile time and emits
`testedBuild:104`. Its source receipt binds current production sources, the
manifest, and native harness. Every run checks original map hashes, native save
continuation, every replay frame, and applicable human viewpoints. Graphics
diagnostic fallbacks cannot count as successful authored rendering.

## Keys Movement evidence

The original D-then-W sequence is retained, including the reported upward-movement
problem after rightward travel. A and S follow it; the harness does not reposition
the civilian or rewrite original triggers to conceal the failure.

| Key | Press frame | Release frame | Required direction |
| --- | ---: | ---: | --- |
| D | 120 | 152 | Right |
| W | 320 | 352 | Up |
| A | 520 | 552 | Left |
| S | 720 | 752 | Down |

Each direction requires the key to be observed in the shared input state, an
authored cardinal Move target (allowing one 8px orthogonal placement snap),
matching native civilian displacement while that target is active,
and a released key. Phase logs retain starting/final coordinates, the authored
order target and location center. All eight press/release commands and all four
directions must pass; unrelated prior movement cannot replace target evidence.
The generation-tagged civilian ID is resolved after restore, avoiding a stale
pointer after the viewpoint checkpoint at frame 400.

Keys gameplay runs request 1600 frames, with save at 800 and continuation through
1280. Viewpoint tests retain 1200 frames and the existing checkpoint at 400. The
longer gameplay window permits all four inputs before the continuation checkpoint.
Other map frame requirements remain unchanged. Keys solo is tested even when
the retained multiplayer sequence fails: an idle peer can obstruct the civilian.
A passing solo mode never changes that multiplayer failure into a full profile
pass. The original obstructed sequence remains a required profile gate.

The final test104 binary has passed the independent solo mode in both timing
profiles: all four directions, eight press/release commands, 1600 frames,
save continuation from 800 through 1280, and exact 1600-frame replay. The
six-human smoke and viewpoint sequences retain the failure: D moves the civilian
from (176,320) to (239,320), where the idle second player's civilian obstructs
it. The next W branch selects (239,320), so neither an upward target nor upward
movement is observed. This mode-specific result does not claim a universal
upward-movement fix. The separate [Keys diagnostic](EUD_KEYS_INVESTIGATION104.md) traces the
authored grid and an unobstructed multiplayer sequence.

## Retained limits and next boundaries

Binggeul passes smoke, solo and six human viewpoints under both timing profiles.
Its gameplay modes request 6000 frames and reach an authored defeat at 1888 with
idle peers, with save at 240, continuation through 720 and exact 1888-frame
replay. Each viewpoint runs 1200 frames. This preserves the prior passing scope;
it is not a completed winning playthrough.

Bounce crosses the newly supported pause flag and now stops at a write to
`0x006C9884` in frame 2. Random Hero Modern crosses palette initialization and
stops at a mouse-state read from `0x006CDDC0` in frame 2. Random Hero Classic
still reaches its authored null-read guard. These later failure boundaries show
progress without establishing either map as playable.

Sniper still stops at `0x0059CC78`; Universe still stops on action player context
`0xFFFF1571`. God Tower 4/5 Modern pass the sight and hallucination paths but
lack demonstrated authored control input in this harness; their Classic timing
guards remain. Futbol lacks demonstrated authored control input, and Korean
Zombie's solo mode remains unproven despite its passing multiplayer/viewpoint
modes. The [Classic results](EUD_CORPUS_RESULTS104.md) and
[Modern results](EUD_CORPUS_RESULTS_MODERN104.md) retain every exact failure.

## Reproduction

After preparing and freezing the production source, compile with
`tests/run_eud_maps104.py --data DATA --maps MAPS --optimization O2 --build-only`.
Use `tests/run_eud_corpus104.py` against that source-bound binary for all 28 Classic
maps and the same 12 Modern maps, then run `tests/summarize_eud_corpus104.py` to
verify the combined receipts and preserved test103 modes. A failed or unexercised authored input remains
unproven; crossing an earlier unsupported address is not automatically a gameplay
pass. Actual requested/reached frames and authored outcomes remain in each report.

These are bounded native checks, not completed winning playthroughs, physical
Android tests or two-phone radio tests.
