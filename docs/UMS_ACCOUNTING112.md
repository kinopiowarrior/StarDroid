# Ordinary UMS transformation accounting, build112

Infesting a Command Center now records the original Command Center as a casualty of its former owner and as a building kill/razing for the Queen player. The existing unit object remains alive as the Infested Command Center. Its later destruction is another casualty with the new type and owner. The Queen itself does not receive a unit kill-count increment from infestation.

This matters to ordinary **Kills**, **Deaths**, and score conditions, the shared leaderboards, and the final score screen. The old code transformed and transferred the building but left a `todo: update scores`, so such objectives could remain false after a successful infestation.

`patches/native-ums-accounting112.patch` adds a narrow nonlethal transformation callback before the old type/owner changes. Existing score and scenario callbacks record the event. Their duplicate-death guards are cleared for the surviving transformed object. No new state, save field, or EUD address is introduced.

Consume already records its valid own-player casualty through `kill_unit`. Retail explicitly declines same-owner kill credit; a Defiler does not gain a player kill score or its own kill-count increment for Consume. Its stale score TODO was replaced with an explanatory comment, without changing that accounting behavior. A separate target-check defect allowed own Protoss units (and non-Zerg critters) because it rejected only Terran. Consume now requires the target race to be Zerg, matching retail; own-player, nonbuilding, non-Larva and stasis restrictions remain.

## Primary evidence

- [GPTP infestation implementation](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/orders/infestation.cpp), blob `aeeb95bb4583bd000855fa5d463d9d6c1355ef46`, identifies the call to original casualty accounting before assigning the new infestation type.
- [GPTP Consume implementation](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/weapons/wpnspellhit.cpp), blob `dca486cdf643ce5830358826a2f7b7da592c4133`, identifies the casualty callback followed by removal and energy gain.
- `tests/inspect_ums_accounting112.py` pins nine byte witnesses in the caller-owned original1.16.1 executable SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Infestation calls `0x488AF0` at `0x4EA550`; type assignment follows at `0x4EA575`. The common function increments the death counter at `0x488B65` and skips same-owner kill credit at `0x488B6C`. This is static inspection only.

The external implementation was used as a reference for factual behavior, not copied. No retail executable or proprietary game data is included in the source package.

## Verification

`tests/create_ums_accounting112.py` creates an original CC0 ordinary UMS fixture without EUD memory actions. `tests/native_ums_accounting112.cpp` issues an actual Queen infestation command, runs360 simulation frames, checks the old type's death/kill/factory totals and score, and confirms that authored Kills+Deaths conditions become true. It checks a later combat death of the transformed building, duplicate callback protection, rejected/full-health infestation, own-player infestation, and retained Consume energy/casualty behavior, with Protoss/Terran/critter rejection controls. Pre-transformation and post-transformation saves plus a full360-frame replay preserve the results.

Run `python3 tests/run_ums_accounting112.py --data /path/to/caller-owned/MPQs`. The runner uses the shared native compile lock and refuses to mark the run passed if compilation inputs changed during the test. Final runtime results are in `validation/ums-accounting112.json`; static evidence is in `validation/ums-accounting-reference112.json`. These are host tests, not physical Android playthroughs.
