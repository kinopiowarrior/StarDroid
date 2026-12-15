# Regression probes for build 236

Use the commands in BUILD-1.9.55.txt. The native executable receives its own working directory for extracted tables. The toolkit does not modify the supplied archives or desktop executable.

Each line of expected.txt holds the case label, caster type, probe order, subject type, setup, offset, second-enemy flag, expected order and expected target. The probe order checks that a spell is available. All technologies are enabled, so the actual order can differ. Numeric cases come from #528–708. B labels are supplemental building checks. H labels are hero controls.

Guard (order 2) means the native side submitted no spell. PC result 0 means the same. Target 1 is the first enemy, 2 is the second, 3 is the friendly subject. Setup 0 places a stationary enemy at full health, 1 reduces its energy to 50, 2 halves HP and removes shields, 3 adds another enemy, 9 attacks the caster, 17 adds an ensnared ally and 90 checks a hero. Other setups use the recorded distance and combat state. Each case runs in a new child process. The native and PC paths use the same unit data. PC comparisons stop at order submission.

The portrait probe reads the built-in mission catalog and maps it to the PC campaign index. Advisor rows contain a mission code, unit type and expected portrait. The response table contains unit type, event (0 selection, 1 order), prior count, muted attempts, cue, talk request, new count and picker state. Audio checks observe the submitted cue and talk request. They supply a successful PC sound callback for enabled nonzero submissions.
