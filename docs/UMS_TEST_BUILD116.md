# test116 implementation notes

Continues the exact delivered test115 source. The current release gates are listed in `tests/release_plan116.json`; older reports remain historical evidence.

## Map list and expansion

List Options now displays only the number of listed rows after filtering. Imported and bundled rows are counted by the same rule.

Classic StarCraft lists maps whose readable scenario content is confirmed as Classic-compatible. Brood War lists both expansions and unclassified content. Classification uses versions, tilesets, units, trigger operands, portraits, availability and technology settings rather than filenames. The catalog is reindexed without losing original import dates. New selections and UMS launch paths reject incompatible content before closing the existing world. Poker Defense is identified as Brood War; Blood Bath remains available in Classic.

Static inspection cannot prove every dynamically generated EUD program. Unclassified maps are therefore omitted from Classic. The native non-UMS loader retains historical Classic-Weave contexts for existing saves, while the new browser no longer offers that expansion map in Classic. See `map-expansion116.md` for precise rules and tests.

## Chinese, Korean and Japanese

Simplified Chinese, Traditional Chinese, Korean and Japanese join the existing interface languages. Interface language, game-data language and map encoding remain separate. Chinese GB18030/Big5, Korean CP949, Japanese CP932 and strict UTF-8 are supported by scenario and game text decoding. EUD text uses bounded automatic detection with Korean fallback; no EUD language selector is added.

Unicode fallback glyphs use installed system fonts, so localized game font archives are not required for rendering. Wrapping, glyph caching and display normalization handle CJK code points. MPQ lookup and compact-cache reconstruction preserve legacy filename bytes and use ASCII-only case folding. A new compact116 stamp rebuilds old generated caches from their imported source bundles.

Synthetic localized archives, actual importer/exporter/native lookup paths and production font rendering are tested. Authentic CJK game archives and a physical Android device were not available. Japanese Classic archives would provide useful real-installation validation; they are not required to install this build. Outgoing UTF-8 chat is unchanged, so raw legacy-byte EUD chat-password scripts are not universally supported. See `cjk116.md` and `cjk-ui116.md`.

## Poker Defense

The original map's slot machine remains unresolved. An ordinary token move enters the machine, three Reaver controls appear, and both their manual Scarab buttons and automatic stop timers execute. The reel pools remain empty, so the map never reaches its three-card payout condition and the token remains trapped. This occurs with both timing modes and in a one-player network match as well as local play. Normal rounds continue advancing.

Tracing every executed creation action, native allocation and movement found no request to populate those reel pools. Requested ordinary unit creation succeeds. The repeated failed Marine allocations are the map's intentional text-display helper, not failed reel placement. The old "slots disabled solo" actions are explicitly disabled, while a separate solo initializer is active; they are not grounds to call the feature intentionally unavailable.

A private diagnostic supplies three known card units to isolate the later steps. The existing map then moves them into the display and executes its jackpot clause. Artificial seeding is not included in the application or delivered map. This isolates the missing initialization without identifying its cause. A working original-game run or editable map source is still needed to distinguish an engine divergence from missing authored logic. No slot compatibility fix or map-defect diagnosis is claimed.

The inspected black strip is authored void terrain: its tile data resolves to black pixels and unwalkable flags. The right-hand dark area is fog. The tutorial Civilian can leave and return with ordinary movement; the actual trapped reward token is the separate payout failure above. The original map bytes are unchanged.

See [the Poker assessment](POKER116.md) for the reproducible commands, observed limits and diagnostic-only isolation test.

## Compatibility and validation

Android version code 116, replay engine 116, Nearby build 116 and Room protocol 84 identify this release. Save schema remains 22. MPQ filename corrections can affect loaded resources and transmission sound duration, so earlier replays must use their original engine. Saved matches restore their recorded state and continue with the corrected engine. Multiplayer participants must all update.

Validation combines content classifiers, CJK UI/codec/font/archive checks, an explicitly unresolved Poker diagnostic, genuine delivered115 save/replay artifacts and retained UMS scenarios. Passed diagnostic checks mean the stated observations were reproduced; the Poker report retains `passed=false` and marks slot gameplay unresolved. This is a targeted release, not a new playthrough of the entire community map collection. Physical Android rendering and live two-phone networking remain unverified.

## Remastered graphics

No HD renderer is added in this release. Full Remastered graphics require a separate asset-loading and GPU-rendering project, including frame alignment, effects and mobile memory management. A terrain-and-few-units prototype is the practical first stage. Polished full support is months-scale work by engineering estimate and requires Remastered assets. See `REMASTERED_GRAPHICS116.md`.
