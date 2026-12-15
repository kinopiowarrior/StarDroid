# StarDroid test118 checklist

Continues delivered test117. Current evidence is listed in `tests/release_plan118.json`; earlier evidence remains historical.

## This update

- [x] Show a separate game-data patch row in App Options, in all nine interface languages.
- [x] Identify the active archive by its full fingerprint; recognized data shows **1.16.1-compatible**. Do not invent an exact executable version for unknown or modified archives.
- [x] Refresh safely across imports, storage changes, same-size replacements and closed/rebuilt Options views.
- [x] Original one-to-four-player cooperative EUD map **Dead Man's Orbit**, with reproducible source and a player guide. All 24 waves completed through ordinary commands in each player count and a sparse solo seat.

## Compatibility and verification

- [x] Retain the unchanged test117 simulation, replay engine 117, Nearby 117, Room 85 and save schema 22.
- [x] Restore six genuine test117 save contexts and match their 240-frame future behavior exactly.
- [x] Accept genuine test117 replays with exact frame and seek parity; accept compatible test117 multiplayer peers and reject incompatible test116 peers.
- [x] Run retained ordinary UMS settings, defense, victory/defeat, cooperative command streams, save continuation and unit-reuse checks.
- [x] Complete all 22 original-map native cases: card rules, economics, real combat, victory/defeat, admission, roster changes, saves and deterministic cooperative commands. Solo replay checks compare every 32 frames plus the final world.
- [x] Pass 376 presentation checks using seven actual native snapshots and 21 composites at 100%, 125% and 150% text size; all 47 briefing lines remain accessible.
- [x] Build and verify the signed ARM64/x86-64 APK with the previous signing identity.
- [x] Independently audit the source package and signed APK, including clean engine reconstruction, exact source snapshot, preserved historical files, map-source reproduction and private-file exclusion.

## Retained support and limits

Test117 transport return, expansion defense, skirmish score difficulty and the safe Poker copy remain. Earlier map classification, CJK text/interface support, AI/fog fixes, campaign restrictions, SCV behavior, Lurker unburrow, HUD shielding, text layout, zoom lock and prerequisites remain.

The protected original Poker map's slot initialization and payouts are still unresolved. Its safe copy keeps the slot unavailable and preserves the token; the new original map does not change that result.

No full community/campaign playthrough, physical Android device session or live two-phone radio match is claimed. Authentic CJK game archives remain untested. Outgoing chat remains UTF-8; EUD scripts comparing raw legacy-codepage password bytes may need a separate adaptation.

Keys Movement, Bounce Ball, arbitrary Windows/DLL execution and previously documented EUD limits remain outside this cycle. Full Remastered graphics are not implemented.
