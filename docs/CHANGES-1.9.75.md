# StarDroid 1.9.75

Build 256 updates the Normal campaign with the Hard campaign option switched off. Skirmish and Hard balance settings are unchanged.

## Campaign changes

- Workers mark a mineral patch when they leave for it. Small work groups can spread out before the first worker arrives. An isolated worker can fall back to a completed refinery.
- Idle Dropships and Shuttles can return to a defended area after the owner starts a town. They stop trying to return to their original post after reaching safety. Transport pickup orders keep their place.
- Computer-controlled larvae use the larva movement order at birth. Turret subunits use their own idle orders.
- Reavers and Carriers can start their first ammunition order on the unit’s own turn. The first Reaver purchase in The Reckoning now matches the PC recording at frame 15.
- Preplaced buried Lurkers can start their guard cycle before the first town update.
- Towns review guard posts and bunker demand on the owner's turn. A replacement request starts a cooldown even if the producer is still busy. Paid guards and bunker reinforcements keep separate training slots.
- The spending queue preserves PC priority ties and the 63-entry limit. Eligible production buildings take work on their own order turns. A planned Terran building that needs gas can prompt a refinery request.
- Research respects script order and busy producers. Protoss towns can request up to two Observers when the transport switch and ordinary production requirements permit it.
- Regional recruitment can select an otherwise unreachable defender when a transport is available. The opening sweep checks air demand before ground demand at depots and applies the PC health thresholds.

## Saves and compatibility

The new save schema is 67. It records mineral claims, queued requests, guard slots and bunker assignments. Old saves load with empty new queues and the existing mission state. Keep a separate copy of a save before returning to an earlier version. Multiplayer peers should use the same build. Older replay headers select the preceding rules.

## What remains different

Later guard destinations, resource deposits, production and combat order can still diverge. In First Strike the PC and port can use different numbers of defenders after the first regional assignment. In Omega the first two research payments align with the additional PC recording while later production times can diverge. The Trial of Tassadar has campaign scenario coverage but no new independent PC recording in this release.

See [the test notes](../tests/compare256/README.md) and [the recorded comparison](../validation/campaign256.json) for scope and counts. These tests do not establish identical play through every mission.
