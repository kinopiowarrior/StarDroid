# Normal campaign transport orders

This is a source candidate for build 257. It starts from the 1.9.75 source and contains no new Android binaries.

## What changed

- After completing a move, an empty computer Dropship or Shuttle goes through normal order completion. The previous code put it straight into pickup idle with an eight-tick delay.
- When the computer checks an available guard transport at its base, the unit can resume its idle order. A return move to another region takes precedence. Loaded transports, pending pickups, active tasks and queued orders keep their existing handling.
- An empty idle transport without a pickup uses standard order activation to return to the computer. This preserves the remaining main timer and resets the order processing delay.
- These changes follow the Normal campaign gate. Hard and skirmish AI logic, camera timing, worker assignments and random-number generation are unchanged.
- Replays with an explicit engine revision below 257 keep their prior transport rules. Save schema 67 remains in use. Nearby and room build IDs advance to 257 with the application to keep multiplayer versions paired.

## What was tested

The host test used PC 1.16.1 recordings and individual PC game routines executed in an isolated emulator. The installer was read as an archive. The full Windows game was not run.

All 204 recorded Dropship observations matched across The Trump Card and First Strike. Four mismatches in the former and ten in the latter were corrected. Overall position and order matches rose from 10,162 to 10,176 of 10,505. PC dispatch checks covered both transport types. The position recordings cover Dropships.

In 272 Normal runs on 64 campaign entries, 1,243 staging decisions on 44 maps agreed with the PC routine on the supplied world state, including 51 cases with no staging region. No tracked wait exceeded 3,000 AI ticks. Seventy-seven checkpoint reloads reproduced 55,440 continuation frames. Those are repeatability tests of the host.

## Remaining differences

Across 17 PC recordings, 5,837 of 24,441 sampled frames agreed on all 45 compared fields after omitting random-state fields, unchanged from the previous source. Unit-count matches dropped from 9,020 to 9,011 in aggregate. First Strike gained one and lost nine. Omega gained three and lost four. Composition gained one. Recorded frame totals do not represent a full state comparison.

Resetting the random state from PC frame boundaries raised the full-field score to 5,857. This experiment uses the host's order of calls because the saved PC records do not contain a caller-by-caller trace. It does not belong in gameplay. A worker allocation experiment lost twelve full-frame matches, so it remains in the external test bundle.

The source candidate has not been validated on Android or through an entire interactive PC campaign.
