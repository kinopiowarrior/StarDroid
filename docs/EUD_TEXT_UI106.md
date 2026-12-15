# Scenario text presentation in test106

The uploaded Single Dark Defense map contains a usable 25,851-byte `STR `
section followed by a one-byte protection section with the same tag. Test105's
Java parser selected the last raw section, so its briefing and cached scenario
labels became empty. The native live-text loader had a separate corresponding
commit-order defect; its fix and native snapshots are documented independently.

Java now retains the last string section containing its complete count header:
two bytes for `STR ` and four for `STRx`. This does not normalize the raw section
inventory or change other section loaders. Complete empty tables still clear
earlier text, and truncated declared counts remain bounded to available offset
entries. The native format selection is preserved: usable `STRx` takes precedence
for versions64/206 or when no legacy `STR ` section exists. A present but unusable
legacy section does not enable an otherwise inapplicable extended table.

Classic string lookup narrows the index to its low WORD at consumption. Extended
string lookup keeps the full index. Raw trigger actions, UI save operands and
native event operands are retained. Native event text/sound indices use unsigned
decimal transport, whereas the objective status uses signed decimal; Java now
decodes those contracts separately. Padded nonzero sound operands also reach the
existing presentation, speech queue and UI restore paths.

The explicit custom-map text-language preference is separate from installed game
language. A custom `NativeCampaign` captures the chosen legacy charset and uses
it for both immutable scenario strings and live native text rows. Valid UTF-8
always takes precedence. Ordinary campaign construction retains the archive
charset. No automatic codepage guessing, new font artwork, replacement map text,
or map rewriting is introduced. The existing Unicode font renderer handles
decoded Hangul when the platform has the corresponding glyphs.

## Verification

`tests/run_text_ui106.py` runs actual production Java parsers and fonts, with
the repository's existing AWT implementation of Android Canvas. It extracts the
runtime-text and briefing-text drawing code directly from `NativeSurface`.
The original game fonts and palette are read from the supplied local archives;
the suite rejects a font fallback for the original English briefing checks.

Coverage includes duplicate and short tables, intentional empty replacement,
bounded partial offset tables, both format precedence rules, raw classic padded
IDs, unsigned event routing, signed objective status, speech queue/restore,
UTF-8 priority, explicit CP949, and archive/custom-map charset isolation.

The unchanged uploaded map's briefing string111 is checked byte-for-byte
(SHA256`5cb96ff17c88b916e824ac1b8f1a60858d1fc2dd3c3305f2d1886a5b2ab2337c`),
with its actual five-second action and original controls. It produces visible
font pixels in all three original race briefing layouts. The actual automatic
scroll exposes the last credit line at4,800ms, before the authored5,000ms expiry;
its visible glyph pixels are compared exactly. A counterfactual build with the
unchanged105 `NativeMapInfo`/`NativeScenarioText` classes and the current presenter
reproduces the blank briefing.

Captured native `EUD96` wire snapshots are consumed without altering their bytes.
The original baseline snapshots produce no text pixels. Fixed native startup,
chooser, start, wave and price-list snapshots produce authored glyph pixels,
including the full price list. Korean Zombie's original padded briefing IDs and
actual CP949 native rows are also checked. These snapshots come from separate
actual-map native runs; the Java suite does not simulate their trigger execution.

Original CP949 string129 is decoded into its authored Hangul and rendered through
the existing font path. The suite additionally checks that the host font can
display each Hangul character, so a generic replacement box is not counted as
success. Custom-map decoding does not change ordinary archive text or sound IDs.

The canonical receipt is `validation/text-ui106.json`; private rendered images,
extracted CHK/font data and native snapshot inputs remain build artifacts. This
is host presentation testing, not a claim of physical Android testing or a full
map playthrough. No private map or game artwork belongs in the source package.
