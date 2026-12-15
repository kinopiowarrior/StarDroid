# StarDroid 1.9.61

Normal Android edition, build 242. This release changes eight non-AI rules since 1.9.60. Most differences concern permission checks or unusual states. The AI still lets Dark Archons skip buildings when choosing a Mind Control target.

## Orders

- The larva order check was backwards. It now accepts a real Hatchery, Lair or Hive and rejects unrelated units. The automatic spawn interval and three-larva limit stay the same.
- The Floor Missile Trap rejects TowerAttack and HiddenGun in the command validator. The trap keeps its visibility orders and automatic behavior.
- Only the Overlord accepts PickupIdle, even before Ventral Sacs. Real passenger loading and unloading still depend on capacity.

## Right clicks

- A Queen or Matriarch follows a damaged Command Center with a stasis timer. When the timer clears, the usual infestation check applies. The test sets the timer directly.
- SCVs, Drones and Probes choose the gather order if a resource flag and an item flag are both set. With only the item flag, they still move. These combined flags are a test condition.

## Production, research and upgrades

- Buildings now check the primary order for unfinished Protoss placement. Add-on construction still checks the secondary order.
- A Factory or Starport reads its linked add-on type for training until the link clears. An active add-on job still blocks production. A destroyed Machine Shop stops granting Siege Tanks when it disconnects.
- Ghost, Nuclear Silo and Battlecruiser requirements use the completed count for Covert Ops or Physics Lab. During destruction, the check changes when that count drops. A detached neutral lab no longer counts for the player.

## Compatibility

The normal package uses the same signing certificate as 1.9.60. Use 1.9.61 on all StarDroid multiplayer devices. New saves use schema 57. Older saves and StarDroid replay origins retain their simulation rules, including after saving again. EUD maps bypass these changes.

## Evidence

| New test group | Decisions | Changed | Still different from PC |
| --- | ---: | ---: | ---: |
| Order permission | 148,554 | 487 | 0 |
| Right click | 108,666 | 396 | 0 |
| Production, research and upgrades | 2,387 | 216 | 0 |
| **Total** | **259,607** | **1,099** | **0** |

The numbers count individual test results. Variations of one rule account for many rows. The comparison runs isolated routines from the supplied 1.16.1 executable. Separate engine tests cover spawning, passenger handling, trap orders, Queen commands and add-on cleanup. Testing did not include a physical Android device, live multiplayer or a full PC playthrough.

See [the comparison guide](../tests/compare242/README.md), [test results](../validation/retail-regressions242.json) and [build instructions](archive/BUILD-1.9.61.txt).
