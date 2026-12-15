# StarDroid test116 checklist

Continues the delivered test115 source. Current validation is listed in `tests/release_plan116.json`; earlier evidence remains historical.

## Requested changes

- [x] List Options shows only the count of currently listed maps.
- [x] Classic StarCraft excludes maps identified as Brood War and maps whose Classic compatibility cannot be confirmed. Poker is rejected before resetting the current UMS world; Blood Bath remains listed.
- [x] Chinese (Simplified and Traditional), Korean and Japanese interface translations.
- [x] CJK game and map text decoding, Unicode glyph fallback, wrapping and bounded glyph caches without requiring localized font archives.
- [x] Byte-preserving localized MPQ lookup and compact-cache rebuild, including encrypted filenames and localized-only entries.
- [ ] Poker Defense slot-machine reel initialization. Entry and stop controls execute, but the original map supplies no reels in the tested runs, preventing payout and trapping the token. No safe causal engine fix was established; a working original-game run or editable source is needed for comparison.
- [x] Inspect the reported black areas: the tested black strip is authored void terrain and the right-hand darkness is fog. Ordinary tutorial-Civilian movement works; the reward-token trap is the unresolved slot failure above.
- [x] Assess Remastered graphics effort; implementation remains a separate project.

## Compatibility

Save schema 22 is retained. Genuine test115 saves restore their original state, then continue under test116. Corrected resource lookup can affect simulation, so replay engine 116 and multiplayer version guards prevent mixing engines. Older StarDroid replays require their original build. Multiplayer participants must all update.

The previous AI/fog fixes, map categories, List/Match/EUD popups, campaign restrictions, multiplayer navigation, SCV behavior, Lurker unburrow, HUD shielding, text layout, zoom lock and complete-prerequisite fixes remain.

## Test boundaries and deferred work

No authentic CJK game archive or physical Android device was available. Japanese Classic archives would allow real-installation checks. Outgoing chat remains UTF-8; scripts comparing typed text with raw legacy-codepage passwords may require a separate adaptation.

The existing test111 community collection is unchanged and is not newly playthrough-tested. Keys Movement, Bounce Ball, arbitrary Windows/DLL execution and the previously documented EUD limits remain outside this cycle. Full Remastered rendering is not implemented.
