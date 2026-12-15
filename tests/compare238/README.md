# Spell decisions and selection audio

From the extracted project root, follow BUILD-1.9.57.txt. For the 238 checks alone, run the following with the five local archives and a supported PC executable.

    python3 scripts/prepare_native.py
    python3 tests/run_retail238.py --only retail238 --core /external/data --work /external/empty-directory --pc-exe /external/StarCraft.exe

The reference path uses Unicorn 2.1.4. The loader checks the SHA-256 of the supplied executable. Omitting the executable uses the stored expectations only. BroodWar.mpq is required for the Countdown check.

## Reading the records

- spells.txt contains a case number or a dash for a control, the two caster types (−1 for no second caster), the subject and the mode. Each of the next two groups contains an order and target index for each caster. The first group describes the new rules and the second describes the old ones. Order 2 is the initial Guard order. Zero means no new order. Target 1 is the subject. See scenes.inc for placements, status flags and conditions.
- decide.py calls PC entry 0x4A13C0 and records orders before movement and payment. It lets the PC code update the target marks. The cases vary the campaign bit, initial search state, random seed and dispatch argument as applicable. The two fixed campaign seeds normally enter the Broodlings search. seeds.txt covers the separate branch using seed 292. The native test also checks that the campaign Queen consumes one draw from stream 42. A separate assertion checks cancellation of another player’s duplicate mark.
- voices.txt lists case ID, unit type, sequence and event. The next two groups each give sound ID, portrait request, click counter and random state for the new and old rules. Sequence 10 combines a muted rollover with Stasis. Sequence 11 omits Stasis and sequence 12 leaves responses on. The test applies the real Stasis effect and clears playback and debounce between clicks. boundary_pc.py intercepts the PC sound and portrait requests.
- countdown.inc runs mission 308 to frame 600. For each enemy it positions a Queen, limits visibility to a single candidate and checks its orders at two energy levels. These controlled checks do not measure natural encounter rates.

The suite requires 640 spell cases, 1,120 companion tests, 385 alternate-seed Queen trials and 4,470 voice events. IDs S001 through S478 cover additional forms, heroes and mixed caster pairs. The list contains 721 scenarios in total, including the 243 numbered ones. Old-rule checks run separately.
