# StarDroid 1.9.52 · private normal build 233

Continues [1.9.51](CHANGES-1.9.51.md). New saves use schema 48. The new rules are versioned for earlier saves and replays. Network games require matching builds.

| Case | What changed |
|---|---|
| 485 | SCVs and Probes use the preview response when a construction site is refused, including blocked and unpowered sites. They switch to the interrupted response if the site becomes blocked after the order. |
| 486 | Drone feedback uses the correct sound entry. The files can sound identical while the mixer applies different priorities and duplicate limits. |
| 487 | Choosing a blocked add-on site gives the parent’s construction response. The landing response is reserved for the Land order. |
| 488 | A Drone that cannot begin its descent gives the landing interruption response before it cancels its build. |
| 489 | A Drone that gets stuck during descent also gives the interruption response and keeps its collision reset order. |
| 490 | An invalid landing preview gives the landing message. A landing interrupted later gives its own voice and marker without adding another text message. |
| 491 | If a placement warning cannot play, it no longer takes the portrait, blinks the minimap or redirects the last-event camera shortcut. Repeated taps still report the placement error. |
| 492 | Personal placement notices stay with the controlling player. They are suppressed for spectators and replays. |
| 493 | A flag beacon whose destination becomes invalid reports the failed placement from the original beacon, even after a change of selection. |
| 494 | Training announces a unit in the simulation step where production completes. Rapid removals and ownership changes before the next screen update can no longer swallow that event. |
| 495 | Both Archon fusions announce on the completion signal. Polling does not announce them a second time. |
| 496 | Ordinary production and morphing use the unit’s assigned ready sound. A silent entry can still have a portrait and location. Interceptors and Scarabs stay silent and do not take focus. The separate hero mode retains its custom voices. |
| 497 | A Lurker checked for a fixed firing arc faces the target during acquisition. The previous path could abort the order. |
| 498 | A fixed attacker with only an air attack can perform its facing check without dereferencing an absent ground attack. |
| 499 | Moving Goliaths, Siege Tanks and their hero variants now use the firing part’s movement when deciding whether a target is within reach. |
| 500 | The maximum range check measures from the vehicle body even when its turret sprite is offset. |

## Verification

The [native fixture](../tests/retail233.cpp) passed 76,693 checks. This includes actual selection, refusal, training, merge, polling, and acquisition paths with caller-supplied data. The [PC comparison](../tests/compare233/placement.py) matched 5,472 site responses, 530 production notification decisions, 12 flag-beacon message cases, 28,820 angles, and 8,352 pairs of movement range decisions. The previous calculation differed in 240 of those range pairs.

The placement and production comparisons capture calls into the sound and event routines using controlled mixer outcomes. The flag beacon comparison supplies the result of terrain validation. The angle and movement routines run with the supplied unit dimensions and weapon data, with controlled positions, movement and visibility. These are isolated comparisons with the original 1.16.1 executable. They do not measure device latency or give a frequency of occurrence in ordinary play.
