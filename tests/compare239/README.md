# Automatic spell checks for build 239

Follow BUILD-1.9.58.txt. Use --only retail239 for these checks alone. Supply the supported 1.16.1 PC executable with --pc-exe for live comparisons. Its SHA-256 is ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46. The executable and game archives are external inputs.

Each space-separated row of expected.txt holds a prior case ID or a dash for a control, a fixture name, four input integers, the expected current order and target, the previous decision and the expectation for an ordinary Medic. Target 1 denotes the intended unit. An order of 0 means no automatic spell. A pair of -1 values means the ordinary Medic check is inapplicable.

- Area inputs specify caster, center, neighbor and visibility. Modes 0, 1, 3 and 4 cover detected cloak, undetected cloak, fog and clear visibility. The center stays visible. A controlled selection of technologies separates earlier spells from the decision under test.
- Medic inputs specify caster, second caster or -1, subject and status. Modes 10 and 13 compare clean and parasitized allies. Mode 18 uses Maelstrom at full life. Modes 19 and 20 set 60 or 61 combined life and shields. Mode 21 removes the effect at 61.
- The host makes real units from the supplied game data. Separate processes exercise the current rules, the same code with the build 239 changes off, and a second Medic while the first has no energy. The role fixture covers save and load, transfer, death, idle orders and the EUD guard.
- Python runs the original PC dispatcher at 0x4A13C0 in Unicorn, stopping on order submission. Medic registration also runs the PC assignment code starting at 0x4A2830. Profiles vary random state, prior search state, campaign state and dispatcher input where applicable. The count of 15,464 includes controls.
- Assertions require all 182 regular IDs from 1133 through 1314, X001 through X081, and the control rows. The 291 additional ordinary Medic scenes make sure the exceptional search remains limited to one Medic per owner.

These tests cover spell choice and Medic ownership. They do not measure path completion, physical device timing or full mission outcomes.
