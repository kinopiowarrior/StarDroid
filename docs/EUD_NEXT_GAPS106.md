# Remaining EUD boundaries — test106

Test106 targets text consumers and the unchanged Single Dark Defense map. Its
current receipts have a targeted scope. Test105's 28-map/80-mode full corpus is
retained as historical evidence, not relabeled as a new full test106 run.

## Remaining map behavior

| Map/context | Latest evidence and remaining work |
| --- | --- |
| Single Dark Defense | Normal start, first-wave and Insert controls pass in Classic/Modern solo and multiplayer. Authored text, all 171 first-wave SCV spawns, saved continuation and exact replay are checked. Complete winning playthrough remains untested. |
| Keys Movement, obstructed multiplayer | The requested x=272 target becomes 239 during path construction, then the authored W lookup chooses the center cell. An ordinary upward order is accepted and then overwritten by the map's preserved Always/Order trigger. Static classic path bounds agree with the 239 boundary. Solo and unobstructed four-direction movement pass; the obstructed original control remains unfinished. |
| Bounce Ball | Its stationary preplaced unit retains cached spatial bounds after a raw dimension shrink. Placement can no longer advance. Existing diagnostics prevent a hang; actual ball-control acceptance remains unfinished. Ordinary solo is also rejected by its original triggers. Briefing string-ID handling is fixed independently of this gameplay boundary. |
| Universe | The original wireframe test leaves its guard bit clear, then authored constants set Current Player to 0xFFFF1571 and issue Wait 0x80000000. The classic consumer would write into unrelated native state, including a CUnit sprite-pointer slot. This is a verified authored boundary, not an ordinary Wait-timing defect. Classic-layout rejection is a strong inference; the original high-level source and successful original-client execution have not been established. |

The [Keys investigation](EUD_KEYS_INVESTIGATION106.md) and
[Universe investigation](EUD_UNIVERSE106.md) retain diagnostic success separately
from map compatibility. No original trigger or session flag is altered to make
these maps appear to pass.

## Retained implementation limits

- Some animation and weapon-effect combinations still require a demonstrated
  native consumer. Recognized opcode counts alone do not establish every
  combination, recursive Init creation or protected main-image destruction.
- Imported graphics support covers declared frames and verified source-backed
  zero-height headers. Nonempty undeclared frames, external pixel pointers,
  missing LO/iscript data and unsupported palette-row selectors remain bounded.
- Additional structural unit fields and allocation changes require verified
  consumers. Unrestricted free-list edits are not implemented.
- Terrain edits update live stores and local queries. Raw writes do not
  automatically rebuild the separate path-region graph or all cached routes.
- Camera coordinates commit at deterministic owner/client trigger-pass
  boundaries. Retail render cadence and parallax buffers are not reproduced.
- A nonzero Move Unit destination whose low byte is zero remains outside the
  supported location range; it is not treated as Anywhere.
- Exactly one initial human client has the supported coherent local-input
  context. Multiple human clients running computer-owned local-input programs
  can require independent local EUD execution state, which remains deferred.
- The UMS/EUD capture-the-flag lifecycle does not add a new lobby game type.

The detailed test105 feature documents remain applicable to unchanged code.
Their historical original-map failures also remain visible: authored speed
guards, solo defeat/victory conditions and deliberately immobile control proxies
are not silently converted into compatibility passes.

## Text and validation limits

Legacy Korean text uses the explicit custom-map text language setting. Valid
UTF-8 is decoded first; ambiguous legacy bytes are not guessed automatically.
Existing saved Unicode dialogue keeps its stored characters, while newly
decoded runtime text uses the current setting. Replay-browser metadata retains
its earlier decoding path.

Old affected saves containing the erroneous collapsed string allocation require
a fresh match. Valid older saves retain strict validation and have separate
continuation checks. See the [text changes](EUD_TEXT106.md).

Host glyph rendering, native playback, Android compilation and simulated
transports do not establish physical Android controls, multi-phone radio
behavior or full winning map playthroughs. Those remain separate validation.

## Outside the agreed target

Arbitrary Windows machine-code/DLL execution, full newer-client/64-bit layouts,
arbitrary custom dialogs/native callbacks, unrestricted graphics/allocation
emulation and replicated independent per-client EUD VMs remain excluded.
