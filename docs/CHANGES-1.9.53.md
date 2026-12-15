# StarDroid 1.9.53 · private normal build 234

Continues [1.9.52](CHANGES-1.9.52.md). New saves use schema 49. The new simulation rules are versioned for saves and replays. Use matching builds for network games.

| Case | What changed |
|---|---|
| 501 | A cloaked unit that dies begins its decloak effect and plays the corresponding sound. A burrowed death clears those flags quietly. Structures retain their separate handling. |
| 502 | Decloaking keeps independently hidden image layers hidden, even when the layer normally remains visible through cloak. |
| 503 | The first cloak frame and subsequent changes request a redraw. Both fade directions follow the original byte counter, including the final decloak value. |
| 504 | Warp textures refresh on each texture step and signal completion on the final step. |
| 505 | The standalone Warp In order now waits for the first animation signal and replaces the sprite images at the unit’s heading. It previously raised an error. |
| 506 | The second Warp In signal restores permanent cloak where required and resumes queued work. Other signal bits survive. |
| 507 | Computer-controlled burrowed units surface before carrying out orders that require it. They keep the original destination and any later commands. |
| 508 | Lurkers can still guard or make a fixed-range attack underground. Spider Mines and commands that belong underground bypass the new transition. |
| 509 | Bunker Guard on a visible unit no longer aborts the simulation. Units inside a Bunker still use the separate garrison routine. |
| 510 | Hover and Unused Nothing now tick the ordinary order timer without aborting a scenario. |
| 511 | Drone Lift Off and Teleport also follow the inactive dispatch path. Normal Drone construction and Recall use their own handlers. |
| 512 | The special movement order shared by Carriers and Reavers now sets the waypoint, handles a Shuttle interruption and resumes, including on Gantrithor and Warbringer. |
| 513 | A Reaver with a target switches to its fighting order after the movement handoff. |
| 514 | The computer can keep pursuing an out-of-range target under the original forced pursuit flag. Ordinary Hold Position and player-controlled orders keep their restrictions. |
| 515 | A failed fighter attack returns control to the computer when its timer expires. An active transport pickup keeps its saved destination. |
| 516 | A destroyed Carrier or Reaver releases hangar links before stored units process their deaths. Launched Interceptors keep their separate expiry timers and launched Scarabs continue independently. |
| 517 | A direct Cloak order can suspend a command without losing its position, target, remembered type or queue. The player’s normal cloak toggle remains a secondary action. |
| 518 | A computer unit remembers its attacker when it activates a new order. Player-controlled units clear that target. Removing the attacker still clears the reference. |
| 519 | An SCV returning to an already finished structure gives the completion response and points back to the worker. It starts gathering at its own completed Refinery. |
| 520 | All six Terran add-ons report a failed unit allocation to the owner. They leave resources untouched. |
| 521 | The game consumes the allocation error after handling it so the same failure cannot reappear on a later operation. |

## Verification

The [native fixture](../tests/retail234.cpp) runs 32,504 checks. The [PC comparisons](../tests/compare234/effects.py) exercise the matching 1.16.1 routines using supplied data. These include 5,904 cloak frames, 162 warp frames, 2,736 warp-order cases, 15 death cases, 43,092 underground order decisions, 138 inactive orders and timers, 48 fighter movements, 64 pursuit decisions, 48 AI handoffs, 12 hangar cleanups, 3,008 return-fire decisions, 64 suspended orders, and 24 construction notices and allocation failures.

The matrix includes synthetic combinations of unit flags and orders. Many do not arise in ordinary matches. The PC tests isolate the relevant decisions and capture calls into the game’s presentation routines. They do not run the Windows client or measure Android audio or graphics timing.
