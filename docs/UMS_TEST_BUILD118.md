# test118 implementation notes

Continues the exact delivered test117 source. Current release gates are listed in `tests/release_plan118.json`; earlier reports retain their original scope.

## Installed game-data patch

App Options now shows **Game-data patch** immediately below the StarDroid app version. The active patch archive is hashed in the background each time Options opens. Recognized data displays **1.16.1-compatible**. Unknown or modified archives display **Unknown**; missing, unavailable and changing files have explicit states. All nine interface languages are covered.

This is the version compatibility of imported patch data. An MPQ does not establish the precise Windows executable revision, and the app does not pretend otherwise. Unknown data continues through the existing import/gameplay rules. See [fingerprint provenance and validation](patch-version118.md).

## Dead Man's Orbit

`DeadMansOrbit-PokerDefense-v1.scx` is an original cooperative EUD Poker Defense map for one to four players. A derelict orbital casino has one shared vault: draw five cards, hold useful cards, buy redraws, and play poker hands to recruit an army. Suits add bonuses. Players can raise the stakes together or spend chips repairing the vault. Rotating house rules and bosses change how the defense plays.

Choose **Brood War**, import the map, and start it as **Use Map Settings**. Each player controls a Dealer at a separate table. The five upper beacons toggle card holds; the lower three control drawing, playing a hand and choosing a plan. Armies defend the central arena and remain directly controllable. See the [player guide](DEAD_MANS_ORBIT118.md) for costs, rewards and tactics.

Surviving troops receive health, shield and energy refits between waves; destroyed troops stay lost. Vault repairs remain a separate paid choice. Enemy strength scales with the active roster, including the limited firing space around the shared Vault in larger teams.

The map uses existing supported EUD text, timing, roster and data-table behavior. It adds no map-specific engine exception. Its source archive contains original scripts and documentation, with a deterministic generator that recreates the delivered SCX without game archives. Game artwork remains supplied by the player's own installation.

## Compatibility

Only the Android application version advances to 118. Native simulation, replay engine 117, Nearby 117, Room 85 and save schema 22 remain unchanged. Genuine test117 saves restore and continue identically; genuine test117 replays retain frame and seek parity. Test117 and test118 have matching multiplayer protocol versions. Use test118 on all devices when validating this release's user interface.

This release preserves test117 transport recovery, expansion defense and score difficulty labels. The separate safe copy of the earlier protected Poker map is unchanged: its broken slot entry remains disabled. Dead Man's Orbit is a new map, not a repair of that slot machine.

## Validation boundaries

Current reports cover patch identification and presentation; the original map's rules, real native gameplay and presentation; genuine baseline compatibility; and retained ordinary UMS behavior. Exact scope and source/input/executable fingerprints are recorded in the release plan and individual reports. The independent integration note accompanies the final artifacts.

The frozen map passed all 22 native cases. Ordinary command-driven strategies completed all 24 waves with one, two, three and four players, plus a lone player in seat four. Final Hull was 13, 26, 33, 40 and 27 respectively. These wins use normal card actions and paid repairs, without injected units/resources or combat micro. Unattended and evacuated defenses also reached real defeats.

The map evaluator agrees with an independent oracle on 2,206 injected-card fixtures across all ten categories. The oracle itself enumerates all 2,598,960 five-card combinations; that exhaustive oracle check is distinct from running every combination through the map. Controls, costs, payouts, refits, troop limits, actual damage/healing, roster changes and Classic/Brood War admission have their own bounded checks. Saved hand/wave continuations match for 400 frames. Four-player and sparse-seat viewpoints match every frame for 2,000 frames. Recorded solo replays match at every 32-frame checkpoint and the exact final world; multiplayer replay playback is not claimed by those solo checks.

The map presentation gate passes 376 checks using seven actual native snapshots and 21 production-renderer composites at 100%, 125% and 150% text size. The compact card display, selected Dealer, command card, table pads, hints and costs remain readable. All 47 briefing lines become fully visible through the existing scrolling presentation.

Automated strategies do not replace human balance feedback. Host renderer and native multiplayer checks do not establish physical Android controls or live two-phone radio behavior. No new complete community/campaign playthrough is claimed. Historical test105 corpus and test111 community evidence remain historical. Authentic localized game installations, arbitrary Windows/DLL execution, Remastered graphics, Keys Movement and Bounce Ball retain their documented limits.
