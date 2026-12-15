# Remastered import conflicts

The failure in the reported screenshot comes from the CASC content selection
stage, after the installation archive has been extracted. The RAR extension
itself does not cause this message.

The previous importer assigned the same Classic conversion priority to
`locales/<language>/assets/rez/<file>` and
`locales/<language>/assets/sd/rez/<file>`. Both names map to
`classic/rez/<file>`. A valid installation containing both therefore failed with
“The installation contains conflicting classic paths.”

The importer now consistently chooses localized SD content over localized
shared content for Classic conversion. Localized content still outranks the
shared SD/base fallback. Both original locale resources remain available to the
language and Remastered systems. The existing music, movie, and Classic star
resource preferences remain intact.

CASC records that resolve to the same output can also be aliases of one payload.
The importer accepts those only when their lengths and nonzero CASC content
keys match. If both content keys are absent, equal nonzero encoding keys are
accepted instead. A path or file size match alone is insufficient. Conflicting
or unproven equal-priority records still fail before output is written, and the
error now identifies the affected relative output path. CASC strict data checks,
size limits, path validation, staging, and archive extraction protections remain
in effect.

Validation:

```
python3 tests/run_casc_conflicts169.py --baseline-source /path/to/StarDroid-1.8.26-source.zip
```

The test compiles the production importer against a synthetic CASC adapter. The
baseline source reproduces the old failure, while the candidate passes 21
scenarios covering all six precedence orders, locale fallback, Classic stars,
localized movies, proven aliases, genuine conflicts, unknown identities, size
disagreement, traversal rejection, cancellation, and strict reads. Results and
source hashes are in `validation/casc-conflicts169.json`.

The reported user's installation archive was not supplied. This fixes a
reproduced cause of the same error; it does not establish which exact pair of
files occurred in that archive. Real RAR extraction and on-device import were
not part of this test.
