# StarDroid 1.9.60

Normal Android build 241. Changes since 1.9.59.

## Changes players can see

- A Medic carrying Parasite can select a teammate for Restoration even when the Medic also needs treatment. This changes automatic target selection only.
- Defilers now evaluate Plague on very wide targets using the same search bounds as the PC game. A Protoss Temple can no longer inflate the score just because its footprint surrounds the search area. Other spells using the same scoring function share the correction.
- Dark Archons keep the existing advantage in Mind Control selection. They can pass over a building and target an eligible unit behind it. In the tested PC scenes, the selector chose the building and the cast check rejected it.
- A unit's local repeat warning timer now pauses while it is inside a transport, bunker or gas building. Unloading resumes the countdown. Fog alone does not pause it. Local timers use the shared 200 ms clock. The global warning timer continues to use 100 ms steps.
- Campaign and ordinary scenario triggers now handle a unit that has entered its death order but is still in the location index. Give Units, Modify Unit Resource Amount and Modify Unit Hangar Count can use the first match instead of skipping to a living neighbor. Set Invincibility also includes the pending unit. Set Doodad State respects the first match without issuing a new animation over a death order. Kill and Remove retain their existing rules.

## Compatibility

New rules apply to ordinary games using simulation version 241. EUD maps bypass them. Older saves and replay origins keep the previous behavior for the changed paths. New saves use schema 56. Multiplayer peers should use matching builds. The normal package uses the 1.9.59 signing certificate.

## Evidence and limits

The supplied game data and executable stay external. The host tests compare isolated 1.16.1 routines with controlled engine scenes. They do not establish full PC parity. No physical Android session or complete PC playthrough was run. See [the comparison notes](../tests/compare241/README.md), [test results](../validation/retail-regressions241.json) and [build instructions](archive/BUILD-1.9.60.txt).
