# Classic UMS action corrections in build 91

Build 91 corrects five behaviors found while auditing the build-90 trigger runtime:

- All leaderboard actions now replace one shared board, including actions owned by a computer. The computer-player visibility switch is also global and survives board replacement.
- Set Alliance Status now applies one Allied Victory mode to the owner's existing allies. Setting an ordinary alliance removes that owner's Allied Victory mode; setting Allied Victory enables it. Other status values mean Enemy. Other owners' relationships remain unchanged.
- The Allies player group selects outgoing Allied Victory relationships. Ordinary outgoing allies belong to Neutral Players. Non Allied Victory continues to require Allied Victory in both directions before excluding a player. The owner is excluded from these relative groups.
- Both Create Unit actions reject requested Players 9–12, including through All Players. Valid mineral/geyser creation for Players 1–8 still redirects ownership to Player 12. Rescuable and neutral slots within Players 1–8 remain eligible.
- Set Doodad State affects one matching unit per action. A location containing multiple matching doors or traps no longer changes them all. Existing non-doodad targets and modifier handling remain supported.

The production changes are reproducible through `patches/native-ums-actions91.patch`. This patch changes `bwgame.h` and `web/campaign.h`; it does not change the save schema.

## Evidence

[scmJS's author-tested action reference](https://docs.scmjs.dev/triggers/actions/) documents shared last-action-wins leaderboards, Greed as combined mineral/gas progress, the Create Unit player restriction, and owner-wide alliance mode changes. Its [player-group reference](https://docs.scmjs.dev/triggers/players-and-groups/) distinguishes ordinary and victory alliances.

[DarkenedFantasies' original technical notes for 1.16.1](https://pr0nogo.wikidot.com/rs-misc) independently give the concrete Allied Victory → ordinary Ally example and define outgoing Allies/Neutral relationships and mutual Non Allied Victory. The working mapmaker example in [this discussion](https://staredit.net/topic/14160/) demonstrates that Allies excludes the owner.

[Blizzard's original StarEdit trigger FAQ](https://classic.battle.net/scc/faq/triggers.shtml), in the door-opening and trap sections, specifies that an action selects only one matching door and applies the same mechanism to traps. [Tuxedo Templar's firsthand report](https://v4.staredit.net/?p=1&st=2411) independently describes first-match selection for ordinary and overlapping units.

## Compatibility

Schema 5 previously stored one leaderboard per owner. Build 91 keeps that layout, mirrors new leaderboard actions into all eight slots, and reads slot 0 as the canonical shared board. Old divergent saves therefore show the saved Player 1 board to everyone until the next leaderboard action. Old saves do not contain the action order needed to recover the historic last owner. Mission objectives and speech muting remain player-local.

No new EUD support is claimed. Existing in-table unused-slot death counters are unchanged. Greed does not introduce an unverified automatic victory rule. Unverified invalid Doodad State modifier behavior is unchanged.

## Validation

`tests/native_ums_actions91.cpp` executes production trigger actions with caller-owned game archives. It covers actual owner-ordered trigger passes, computer-owned boards, global visibility, unsigned combined resources, Greed goals, player-local objectives/speech, divergent legacy saves, force-initialized alliances, outgoing versus mutual relationships, invalid alliance values, attack-target cleanup, creation ownership, both property-bearing Create variants, unit palette restrictions, and single-door/trap changes.

Run the focused regression against a prepared engine:

```sh
python3 tests/run_ums_actions91.py --data /path/to/caller-game-archives --engine-dir native-engine
```

The report `validation/ums-actions91.json` records source and binary hashes and identifies the engine stage tested. The initial audit used an isolated baseline-90 engine plus this patch. The final report was rerun against the merged build-91 engine with both action and loader patches. `tests/native_ums_presentation89.cpp` now expects the shared board while retaining its independent objective, speech, network-save and viewer checks. These are host-runtime checks, not a claim of physical-device testing or exhaustive original-engine parity.
