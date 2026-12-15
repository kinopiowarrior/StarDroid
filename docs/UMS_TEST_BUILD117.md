# test117 implementation notes

Continues the exact delivered test116 source. Current release gates are listed in `tests/release_plan117.json`; older reports remain historical evidence.

## Transports

Easy, Normal and Hard skirmish computers recover idle, empty Dropships, Shuttles and Overlords after evasion or delivery. They choose a surviving completed owned depot, even when the original main base is gone. Visible anti-air near a destination excludes that depot. The recovery does not interrupt active transport jobs, passenger pickup, queued commands, evasion, escorts or reserved roles.

The native engine already records ordinary Move orders, so this needs no new save field or transport phase. The save validator also accepts the existing builder-delivery phase 2 only for valid builder missions. Combat airlifts cannot use that phase. The tests exercise actual unloading, evasion, damaged transport recovery and destruction, all three races and difficulty levels, and save/restore continuation. Destinations are checked for visible danger; no global anti-air route planner is added.

## Expansion defense

Native skirmish defense observes visible threats near live owned buildings, including unfinished expansion depots. Available defenders are selected without the old 1024-pixel main-base search cutoff. Separate base sites receive a first responder before one large raid can consume all reserves. Response strength and the number of new reservations are bounded; healthy attacking waves, transport jobs, workers, spellcasts and queued orders keep their work.

The existing regional defense records preserve assignments across saves. Original AI, campaign and UMS authored defense retain their own policies. A base with no reachable capable reserves cannot be guaranteed protection. Tests cover distant/new/unfinished bases, simultaneous raids, an inactive main-town manager, unavailable or incapable troops, actual travel and combat, and save continuation. Patch-off controls reproduce the missed responses.

## Score screen

A skirmish computer's difficulty follows its race, for example `Terran (Normal)`. Easy, Normal, Hard and Original use the existing localized difficulty names. Identity comes from the initial match roster, so defeated computers and loaded/replayed skirmishes retain the label. Human, campaign and UMS rows are not given a guessed skirmish difficulty.

Native score export appends an optional numeric 21st field. Existing 20-field records remain readable. The presentation tests render all races and four difficulties in all nine interface languages at three scales, using imported classic score artwork and fonts. Native tests cover solo/network contexts, saved games, replays, defeated players and unchanged world hashes while reading scores.

## Poker Defense

Import the separately delivered `PokerDefense7SOLO-SafeSlots-test117.scx` and start a new match. This copy enables the map's existing return guard and disables the broken slot entry. It preserves the reward token and does not invent cards or payouts. The slot machine itself remains unavailable. Existing saves contain their old map data and are not repaired by importing a new copy.

The repair changes six scenario action-flag bytes while preserving the protected archive layout and metadata needed for startup. Exact constraints and runtime results are documented in `POKER117.md`. The original map and the historical community map pack remain unchanged.

## Compatibility and validation

Android version code 117, replay engine 117, Nearby 117 and Room 85 identify this release. Save schema 22 remains. Six genuine test116 save contexts must restore exactly and continue deterministically under 117. Old replays reject before replacing a running world. Multiplayer participants must all update.

Tests combine native feature probes with patch-off controls, score presentation checks, genuine 116 compatibility artifacts and retained ordinary UMS settings, defense, victory/defeat and cooperative behavior. The APK contains both ARM64 and x86-64 native libraries and retains the previous signing identity. No physical Android device, live two-phone radio match or full community/campaign playthrough is claimed.

The test116 map classification and Chinese/Korean/Japanese support remain. Authentic CJK game archives were not supplied for installation testing. Remastered graphics, arbitrary Windows/DLL execution, Keys Movement and Bounce Ball remain outside this release.
