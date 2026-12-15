# StarDroid 1.9.58

Private normal Android build 239, based on [1.9.57](CHANGES-1.9.57.md).

## Computer spell choices

- A computer caster still needs a visible, detectable center for its area spell. Nearby enemies in fog or under undetected cloak can now contribute to the score around that center. The change covers the shared area calculation, including both EMP passes. Loaded, invulnerable and off-map units retain the original exclusions.
- After the local Restoration search, the designated Medic can search the map for units affected by Parasite or Maelstrom, including those with 60 or fewer combined life and shield points. Other Medics keep the normal search. An idle Medic can respond without first getting a Guard order.
- Each computer player keeps its own designated Medic. Spending energy does not transfer the role. A replacement can take it after the original dies or leaves the player.

The previous review listed 182 regular cases and 81 additional campaign examples. The changes address those cases. Decisions about range boundaries and tied targets found during the subsequent review are separate follow-up work.

## Compatibility and checks

Manual spell targeting is unchanged. These automatic rules are disabled for EUD scenarios. New saves use schema 54 and retain the designated Medic. Older saves and replays retain their earlier simulation rules. Use matching build 239 clients for multiplayer.

The host test log covers 25 suites and 82 steps including compilation. Tests exercise prior-version continuation, campaign starts, combat, triggers, audio, effects and the HUD. The new test compared 871 scenes with the original PC 1.16.1 routines across 15,464 dispatches. See [test details](../tests/compare239/README.md).

The normal APK contains ARM64 and x86-64 libraries. It passed signature and alignment checks. These are isolated routine and host-engine comparisons. A complete PC playthrough, physical Android device test and live multiplayer match are outside this verification.
