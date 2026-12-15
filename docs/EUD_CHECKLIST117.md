# StarDroid test117 checklist

Continues delivered test116. Current validation is listed in `tests/release_plan117.json`; earlier evidence remains historical.

## This update

- [x] Empty skirmish transports return to a surviving owned base after evasion ends. Covers Dropships, Shuttles and Overlords on Easy, Normal and Hard.
- [x] Empty transports return after cargo delivery, without interrupting active jobs, queued commands or evasion.
- [x] Distant and unfinished expansions can recruit available defenders. Separate threatened bases receive a bounded response, including after the original main base is destroyed.
- [x] The score screen shows skirmish bot difficulty after race, using the initial computer identity and recorded policy. All nine interface languages and three UI scales are covered.
- [x] Existing builder airlift phase 2 can be saved and restored; invalid combat phase 2 remains rejected.
- [x] Separate safe Poker copy: blocks the broken slot entry and preserves the token, including when the return area is full. Import `PokerDefense7SOLO-SafeSlots-test117.scx` and start a new match.
- [ ] Original slot reel initialization and payout compatibility remain unresolved. The safe copy keeps the slot machine unavailable; no artificial cards or payouts are supplied.

## Compatibility and verification

Save schema 22 remains. Six genuine test116 save contexts restore their original state and continue deterministically under test117. Replay engine 117 and multiplayer guards prevent mixing simulation policies. Earlier StarDroid replays require their original build; all multiplayer participants must update.

Transport and expansion checks compare the corrected code with controls that reproduce the old failures. Score validation uses actual native records plus the production renderer. Retained UMS scenarios cover settings, rescue players, defense, victory/defeat, cooperative command streams, saves and unit reuse.

## Retained support and limits

The test116 listed-map count, content-based Classic/Brood War admission, CJK interface/text support and localized archive lookup remain. Earlier AI/fog fixes, map filters and popups, campaign restrictions, SCV behavior, Lurker unburrow, HUD shielding, text layout, zoom lock and complete prerequisite lists remain.

A safe Poker workaround is not a working slot machine. The original map and historical test111 community collection remain unchanged. No full community or campaign playthrough, physical Android device or live two-phone radio validation is claimed.

Authentic CJK game archives remain untested. Japanese Classic archives would allow real-installation checks. Outgoing chat remains UTF-8; EUD scripts comparing raw legacy-codepage password bytes may need a separate adaptation.

Keys Movement, Bounce Ball, arbitrary Windows/DLL execution and previously documented EUD limits remain outside this cycle. Full Remastered graphics are not implemented.
