# EUD timing choice in test99

Use Map Settings now shows **EUD: Classic 1.16.1** in the existing top-right
settings control. Press it to choose **EUD: Modern**. The choice is available
in solo custom setup, multiplayer game creation, and the host's lobby. Other
players see the host's choice. Normal melee/FFA/team games retain Hero Mode in
that position. No additional row or overlapping hit target is added.

New maps default to Classic. An explicit choice is remembered for that map's
filename; no map names, hashes, or trigger patterns select a profile. See
`EUD_TIMING99.md` for the two timing-view contracts and their limits.

The setting travels in validated `MatchSetup` JSON, is copied into the lobby
configuration, and reaches native initialization before the first trigger
pass. Changes rebuild the prepared world and require peers to become ready
again. Guests, an active countdown, a running match, and resumed games cannot
change the profile.

Pre99 saved-game JSON has no setting. It decodes to the explicit legacy
profile0 and displays **EUD: Legacy StarDroid** while resuming. New games may
only select1 or2. Native save migration and replay initialization independently
retain the recorded timing profile; the host's current preference cannot
replace saved timing.

All three labels and validation errors have English, Russian, German, Spanish,
and French translations. The separate timing UI render check uses the actual
imported FONT decoder and exact production button drawing methods through an
AWT Canvas shim. It verifies60 enabled/disabled/hotkey renders across the five
languages, with no changed pixels outside the190×20 control. All plain labels
fit the182px caption area; the widest tested label is175px. Button font choice
now considers the final translated caption and any automatic shortcut suffix,
so a suffix cannot cause a setting that would fit in the smaller original font
to be shortened. The test requires every rendered caption to retain all text.
Russian characters
use the existing Unicode fallback with desktop font metrics. This does not
claim a complete Android screen render or physical device testing.

`EudTiming99Test` exercises the actual room protocol with three peers, host
moves, both new profiles, unauthorized/late changes, malformed JSON, save and
resume, and authored frame pacing. `run_ums_network99.py` includes it in the
full Java network gate. `run_eud_timing_ui99.py` reproduces the bounded render
check using caller-owned core archives; those archives and rendered excerpts
are not distributed in the source archive.
