# StarDroid 1.9.55

Normal Android build 236. The previous version was 1.9.54, build 235.

## Automatic spell decisions

The computer now checks actual HP and usable shields. A Battlecruiser will pass over an ordinary Marine. The normal Yamato durability band is 200 through 450, inclusive. Occupied bunkers and armed, grounded buildings have separate eligibility rules. Player-issued commands still use the regular command system.

The spell selector also checks whether an enemy is actively threatening an ally, the value of nearby units, available energy, status effects, and the risk to friendly units. Casters check their own spells in order of priority. Area spells retain their chosen unit and position. Automatic dispatch covers the ten standard caster types used by the PC routine. Explicit hero orders and existing scenario command handling remain available.

The regression set covers 181 mobile matchups (#528–708), 101 additional structure matchups, and 84 hero controls. A match requires the same order decision and unit target, including a decision to stay on Guard. The tests exercise one isolated decision with visible units. Combat movement, subsequent order completion, damage and the complete mission AI are outside this comparison.

## Campaign, voices and portraits

- In the original Protoss missions 7 through 10, selecting a building that uses the Protoss advisor now shows Fenix. Missions 7, 8 and 10 had affected player buildings at startup (#709–711).
- Disabling selection or order responses lets the local voice picker advance silently. Suppressed sounds leave the last audible response and annoyed-click sequence intact (#712–713).
- Building selections no longer request talking animations from the selection sound. The Egg and Lurker Egg can request their annoyed animations (#714–718).

## Compatibility and verification

New games use the new rules. Saves now use schema 51. Earlier saves and replay footers select the original simulation rules. Loading a 1.9.54 save, resaving, continuing, playing its replay and seeking were tested against checksums at frames 300, 450 and 600. Network peers should use the same build. EUD maps retain their previous automatic spell and response handling.

The native changes are applied by scripts/prepare_native.py. The new case definitions and PC probes live under tests/compare236. The validation directory holds build receipts and the host test report. The PC checks execute selected x86 routines with fixture state. The host tests do not substitute for Android hardware, live multiplayer or full desktop playthroughs.

## Known follow-up work

The separate build 236 audit describes decisions about hallucinations, protection of allied armies and EMP against groups with low individual shields. Those observations are open for a later build.
