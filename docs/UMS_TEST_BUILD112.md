# StarDroid 1.1.1 UMS test112

This build continues the exact delivered test111. It restores more of the original-script AI behavior and exposes it as **Original**, a fourth CPU difficulty. Easy, Normal and Hard retain their numeric settings0,1,2; Original is3. Hard remains the default. UMS maps continue to select their own AI scripts.

Original uses each race's imported Classic or Brood War custom-level AI script. It avoids the additional skirmish roster/automatic-hero/upgrade/timed-attack policy used by the other three choices. The implementation restores native town, production, region, scouting and attack behavior; it does not execute the original Windows binary or promise frame-exact retail scheduling.

New AI state includes global need requests, one-shot production requests, default-production and supply-timing policy, region flags and scouts, and persistent attack targets/phases/repetition. Player-wide spending honors authored priorities; campaign requests survive resource shortages. Multi-town gas staffing and UMS Archon merges use the correct town and policy rules. The missing instruction-value inventory is closed. Behavioral tests and the primary-reference witnesses remain the basis for individual compatibility claims.

Solo EUD trigger lists now participate in authored Center View and cinematic skipping. Scroll continuation is bound to a live node, owner and action; unlinking or mutating that action cancels its owned wait. Replays retain canonical camera and skip commands. Multiplayer projection, paused actions and the original expansion-campaign skip restriction keep their established contracts.

Queen infestation now records the original Command Center's loss and the attacker's razing score before transformation. A later death of the Infested Command Center is a separate event. Consume's same-owner accounting already matched the checked original routine and is covered without inventing extra kill credit.

Imported solo UMS maps now follow Set Next Scenario after victory. Successors resolve only against already imported map filenames and retained ZIP paths; missing or ambiguous matches show an explanation. Save/resume preserves this authored successor. Defeat, draw, replay and multiplayer do not auto-chain.

Save schema21 stores the added state and validates the CPU policy. Genuine test111/schema20 saves are migration inputs, including active camera scrolling and Hard melee. Earlier save schemas keep their versioned readers; a previous-build save cannot be resumed under the newly introduced Original policy. Network/replay versions move to112, with Room protocol81, so incompatible peers/recordings are rejected instead of mixed.

The final validation inventory is `tests/release_plan112.json`. Source reconstruction, current-source test receipts, Android ABI builds and signer identity are sealed in the release/artifact reports. Historical tests and reports remain unchanged. The community map ZIP remains the delivered111 collection with its existing bounded evidence; no fresh full-corpus or full-winning-playthrough claim is made.

Remaining boundaries: native scheduler/pathfinder adaptations, exhaustive campaign/map completion, physical-phone/radio validation, and the previously excluded EUD Windows/DLL/native callback/allocator behavior. See `EUD_CHECKLIST112.md` and the feature-specific112 documents for scope.
