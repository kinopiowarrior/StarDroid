# Match Options in test113

Custom and multiplayer setup now open a Match Options popup. Hero Mode moved there. Use Map Settings retains its separate EUD options button and keeps Hero Mode unavailable.

The shared setup contains four optional rules:

| Bit | Rule | Default |
| --- | --- | --- |
| 1 | Expanded larva selection, replacing the old device-wide original-selection switch | Off |
| 2 | SC2-style larva morphing: one larva per press | Off |
| 4 | Idle workers harvest when the match starts | Off |
| 8 | Smart casting: one eligible caster per cast | Off |

Existing larva preferences migrate once into the default custom/multiplayer setup. Later control-preset changes cannot change match rules. Campaigns use the normal larva behavior. Changing maps or moving between melee and Use Map Settings preserves these four choices; an imported UMS scenario chain also preserves them.

The host controls multiplayer options. Changes invalidate readiness and reconfigure every player before starting. Guests and resumed, closed, countdown or running matches cannot change them. The setup serializes its exact mask, rejects unknown or noninteger values, and copies it into saves. Old setup metadata without the field selects zero, so device preferences cannot silently alter an old save. The native layer validates the immutable mask when restoring, and stores it in current saves and replays.

Java validation runs all sixteen masks through production setup parsing, Room/Nearby configuration and save/resume flow. The popup validation executes the actual drawing and callbacks with the caller's original game fonts and a host Canvas adapter; it covers five UI languages, wide/portrait/landscape captures, host/guest/resume guards, and both UMS buttons. Native mechanics and Android signing are covered by their separate test113 reports. These checks do not claim physical-phone or radio testing.
