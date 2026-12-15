# Brood War Protoss 5 cliff combat review

No combat behavior was changed for build 170. The screenshot matches the lower-left satellite dish, two towers and refinery in the original **The Battle of Braxis** map (`campaign/expprotoss/protoss05/`, catalog 305).

The light walkway really is higher terrain. Original CV5/VF4 data reports height 2 at the sampled walkway positions and height 1 at the nearby bunker at `(1296,2944)`. This is not merely a decorative rail. However, the original game's higher terrain does not make units immune to ranged fire.

## Verified behavior

The test loads the unchanged user-supplied `BroodWar.mpq` and original game data, then exercises the existing native combat functions on that map:

- A ground Marine at the bunker position cannot normally see the sampled high-ground target. Firing is rejected while the target is hidden.
- Air spotting reveals the target. Positive checks put both a Marine and bunker occupant in range and facing the target, then verify that the firing path starts cooldown and creates a new bullet. A high-ground attacker is also revealed to the player it damages, allowing return fire. A screenshot alone cannot establish which source supplied visibility at that instant.
- The mission already gives the Terran player U-238 Shells. Native Marine range is 128 px, plus 32 px for that upgrade. Bunker occupants use the original internal 64 px bonus. The range calculation agrees with GPTP's reconstruction of original StarCraft behavior. These are engine distances between collision rectangles; do not equate them with a ruler measured from the outer bunker artwork.
- The representative walkway position `(1176,3080)` is 150 px away by native rectangle distance, within the upgraded bunker's 224 px internal range. This establishes that the depicted area is reachable; it does not identify the precise shooter or every unit position in the user's frame.
- Both an ordinary Marine and a loaded bunker Marine receive the uphill miss penalty. Testing every possible random byte gives 120 misses and 136 hits per 256 outcomes. Every miss applies zero damage; every hit damages the target.
- Exact range boundaries are accepted and one pixel beyond them is rejected. A bunker also stops firing at a target when its visibility is removed.

The test manually controls units, visibility and RNG to isolate each rule; it is not a replay of the user's particular battle. The retail map geometry itself is not modified. No campaign balance, AI, fog, weapon range or miss chance was changed.

## Source comparison

The following complete functions are byte-identical to the pinned upstream `heiner/openbw` source at `469d2037e2fd03085dac4729912f4188bc2a778b`: `weapon_max_range`, `unit_target_miss_chance`, `unit_dodge_chance`, `unit_can_see_target`, `try_attack_something`, and `initialize_bullet`. The report records their hashes and exact compiler inputs.

Primary references checked:

- Blizzard's [High Ground and Cover](https://classic.battle.net/scc/gs/hc.shtml) explains uphill return fire and the high-ground visibility advantage. Its printed 70% accuracy is outdated and is not used as the engine's numeric expectation.
- Blizzard's [Marine guide](https://classic.battle.net/scc/terran/um.shtml) documents base range 4 and the U-238 increase.
- [GPTP original weapon-range reconstruction](https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/unit_stats/weapon_range.cpp) documents the internal 64 px bunker bonus and 32 px Marine upgrade.

Run with external retail data:

```sh
python3 tests/run_cliff170.py --data /path/to/retail-data
```

Required files: `StarDat.mpq`, `BrooDat.mpq`, `patch_rt.mpq`, and `BroodWar.mpq`. Retail data and diagnostic image captures are not distributed in the source package. The test generates a full-map render, local elevation samples and a JSON validation receipt. Physical Android play and the exact user's saved battle are not covered.
