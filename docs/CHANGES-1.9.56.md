# StarDroid 1.9.56

Private normal Android build 237. The prior version was 1.9.55, build 236.

## Computer spell choices

- **#719–747**. A Science Vessel considers a damaged allied unit for Defensive Matrix even when another player owns it. The order still needs a target in combat with enough maximum HP and at most 75 current HP. Other support spells retain their own ownership rules.
- **#748–754**. The AI now scores the entire EMP group before checking the individual unit. Four enemies with 50 shields each meet the 200-point search threshold. Four with 49 each fall short. The PC then checks the selected unit again before firing. It can cancel the order without spending energy when the unit has under 100 shields and under 100 usable energy. A valid center still allows the shot.
- **#755–889**. Automatic enemy spell searches can consider visible, detected hallucinations. The individual spell filters still apply. In particular, a Queen does not treat a copy as a real energy user when judging Parasite. Firing controls cover a visible Carrier copy, a hidden copy and a real Carrier.

These changes apply to new games with stock rules. The earlier automatic path remains in place for EUD maps. Manual orders, unit costs, the late cast validator and the AI searches used for other actions are unchanged.

## Saves and testing

The save schema is 52. Previous saves and replays keep their simulation rules. Use matching builds for network games. The compatibility check compares a save, a second save after resuming, linear replay and a backward seek against recorded checksums at frames 300, 450 and 600.

The build 237 tests cover 2,029 decisions where 16 PC input combinations agreed, including the 171 numbered cases and 103 additional examples. Legacy controls rerun those 274 setups with the prior rules. The previous 191 cases also remain in the regression suite. See BUILD-1.9.56.txt and tests/compare237/README.md.

The wider comparison report contains open findings for a later build. Its unit combinations are controlled tests. They do not predict frequency in ordinary play. Tests ran on Linux using the Android simulation code and selected original PC routines. Full desktop playthroughs, live network matches and physical Android hardware were outside the test.
