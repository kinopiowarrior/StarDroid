# StarDroid 1.9.57 · Android build 238

This private normal build addresses cases #890–1132 from the 1.9.56 comparison. The 243 cases and 478 related examples share a few underlying behaviors.

## Automatic spell choices

- **#890–1003, competing orders.** When two computer players or two casters choose the same unit in one frame, the first accepted order temporarily reserves it. The next caster checks the chosen target before submitting its order. A failed check does not redirect that spell to the runner-up. Parasite has an independent reservation. The simulation drops the reservations when the frame changes or the state is restored.
- **#1004–1047, Restoration.** When the usual durability and ownership checks pass, a Medic can respond to acid spores. Blindness alone no longer triggers that automatic search. Manual Restoration keeps its existing behavior.
- **#1048–1071, campaign Queens.** A fully charged Queen can use Spawn Broodlings in a mission. The low byte of the campaign decision draw selects a separate Parasite search when it equals 1. Other draws allow Broodlings and Ensnare. In the controlled Countdown checks, Queens on both enemy teams chose Broodlings at 175 and 250 energy against either a Zealot or a Dragoon. They passed on a Probe in the same setup.
- **#1072–1092, other players’ marks.** Outside the campaign, the Queen can consider a target marked by a different player. A mark from its own player excludes the target at search time. The later cast check still rejects an already marked unit.

## Voices after Stasis

**#1093–1132.** At the end of the annoyed responses, one muted selection now resets the cycle. Clicking during Stasis and again after it ends gives the expected response sequence. The Marine now requests cue 280 on the fourth click after Stasis in this test. All 81 tested types and forms match on cue, portrait request, counter and random state.

## Compatibility and verification

New stock games use the new rules. The simulation stores its rule version in save schema 53 and replay engine 238. Earlier recordings and saves retain their previous behavior. EUD maps keep their existing decision paths. Network peers should all use build 238.

See [the test notes](../tests/compare238/README.md), [host test results](../validation/retail-regressions238.json) and [Android package checks](../validation/android-default238.json). The comparisons run native code on Linux and selected functions from the original PC 1.16.1 executable. They do not cover a complete campaign playthrough, physical Android hardware or an online match.
