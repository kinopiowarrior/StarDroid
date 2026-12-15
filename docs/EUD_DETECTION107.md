# Pre-launch EUD options visibility — test107

The map preview can identify the memory-trigger signatures that enable the
current native EUD engine before starting a match. It does not need to infer
this from the map name or run the map first.

`NativeMapInfo.usesEud` exposes the existing scanner's result. Both the native
admission helper in `native/ums_compat.h` and the prepared engine's
`load_map_data` use the same Deaths/SetDeaths rules: extended player operands,
extended unit operands, or the EUDX mask marker. Trigger ownership, disabled
records, normal terminators, and repeated TRIG sections retain their existing
meaning. MBRF briefing actions do not enable the game memory interpreter.

The new visibility contract is deliberately conservative:

| Classification | Result | EUD options button |
| --- | --- | --- |
| Detected | `usesEud` is true | Available in UMS setup |
| Ordinary | No signature, complete ordinary traversal | Hidden |
| Unknown | No signature, but traversal or authored extensions are uncertain | Available in UMS setup |

`showEudOptions107()` returns `usesEud || !eudDetectionComplete`. The UI needs
a successfully loaded map preview before offering its options. A signed section jump, cycle,
oversized protection marker, incomplete trailing header, active unknown
condition/action type, or nonstandard-owner effects makes a negative result
uncertain. These checks do not change section loading, native admission, or
the map itself. Existing malformed-record errors remain errors.

Ordinary maps can still need Korean or Russian decoding. Their text-language
control remains available in the existing map-information popup opened from
the thumbnail. The EUD popup and map-information route use the same preference;
no duplicate global App Options entry is needed.

## Validation

`tests/run_eud_detection107.py` compiles the actual Java metadata parser and the
actual standalone native admission helper. It compares their results on 39
synthetic boundary cases, all 107 unchanged maps from the delivered test106
pack, and the bundled ordinary Weave and Eclectic Defense maps. The synthetic
cases include unsigned operands, wildcard unit IDs, EUDX masks, disabled and
unowned triggers, disabled zero actions, condition/action terminators, repeated
TRIG sections, briefing-only signatures, protected tails, signed cycles, and
nonstandard owners.

The current report is `validation/eud-detection107.json`. It records source and
input hashes, the exact classification of each map, and native/Java parity.
The maps and extracted scenario bytes stay in the ignored test directory.
Popup rendering and input behavior are covered by the separate UI gate.

## Limits and later work

This predicts current engine admission; it is not universal EUD detection and
does not establish map compatibility. In particular, it does not infer arbitrary
Windows code, future client layouts, native callbacks, or ignored payloads from
their surrounding bytes. Such formats need an explicit loader and an updated
admission/classification contract before implementation. Unknown input remains
accessible rather than being silently labeled ordinary. No filename list or
map-specific exception is used.
