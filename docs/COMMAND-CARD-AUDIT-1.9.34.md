# StarDroid 1.9.34 command-card audit

Each cell lists three buttons from left to right. A dash means the slot should be empty. The table describes the corrected card for the game state visible in each screenshot.

| Screenshot and state | Top row | Middle row | Bottom row |
|---|---|---|---|
| 79645 · Selected idle Nexus, 146 minerals | Train Probe · — · — | — · — · Set Rally Point | — · — · — |
| 79647 · Selected idle Nexus, 50 minerals | Train Probe · — · — | — · — · Set Rally Point | — · — · — |
| 79649 · Classic Nexus visible, nothing selected | — · — · — | — · — · — | — · — · — |
| 79651 · Same selection, Miscellaneous open | — · — · — | — · — · — | — · — · — |
| 79653 · Factory positioning its Machine Shop | — · — · — | — · — · — | — · — · Cancel placement |
| 79655 · Factory constructing its Machine Shop | — · — · — | — · — · Set Rally Point | — · — · Cancel add-on |
| 79657 · Science Facility constructing an add-on | — · — · — | — · — · — | — · — · Cancel add-on |
| 79659 · Airborne Science Facility | Move · Stop · — | — · — · — | Covert Ops · Physics Lab · Land |
| 79661 · Linked Nydus Canal | — · — · — | — · — · — | — · — · — |
| Earlier report · Hatchery morphing to Lair | Select Larva · Set Rally Point · — | — · — · — | — · — · Cancel morph |
| Earlier report · Reaver with seven Scarabs | Move · Stop · Attack | Patrol · Hold Position · — | Build Scarab · — · see below |

The Reaver screenshot cuts off the bottom row. The wireframe shows seven Scarabs in stock. Cancel belongs in the lower-right slot only while another Scarab is queued. The screenshot cannot establish the queue state. The floating Build and Cancel buttons in 79653 confirm a location on a touchscreen, separately from the command card. The other attachments show App Options, Discord messages, or issue reports and contain no gameplay command card.

## State changes checked

- A selected Nexus gains Cancel in the lower-right while a Probe is queued. Cancel removes the last queued unit. The idle card returns when the queue is empty.
- A second idle, grounded Science Facility can still research while the first constructs its add-on. An idle Facility offers EMP Shockwave, Irradiate and Titan Reactor across the top row when available. Covert Ops, Physics Lab and Lift Off occupy the bottom row while their requirements permit them.
- Placement Cancel leaves the building idle. Once construction starts, Cancel orders that particular add-on to stop. A delayed tap from the placement screen cannot cancel construction that has since started.
- An unlinked Nydus Canal has Build Exit in the upper-left. Both ends have an empty command card once linked.
- The Reaver's Attack button is disabled with zero Scarabs and enabled with seven. Both Hatchery-to-Lair and Lair-to-Hive morphs retain Select Larva.

## Other buildings

The same slot, icon, availability and original-hotkey checks cover all 51 playable Brood War building types. They also exercise campaign structures, flag beacons and map-defined button overrides.

| Race | Playable buildings | Examples of state changes checked |
|---|---:|---|
| Terran | 18 | Add-on placement, cancellation, detachment and completion. Lift, land, queue capacity, bunker passengers, turret orders, and arming a Nuclear Silo. |
| Protoss | 16 | Warping in, power loss, production, full queues, research, upgrades, prerequisites, and Shield Battery availability. |
| Zerg | 17 | Hatchery and Lair tier morphs, colony and Spire morphs, Infested Command Center flight and production, Nydus links, and research with or without its prerequisites. |

## Verification

The reference was the original Brood War 1.16.1 button data. StarDroid's native gameplay tests drove selection, placement, production, research and cancellation with the original game archives. The Android HUD tests checked all nine slots for each captured state. They compared the command icon, enabled or disabled appearance, and empty slots. Occupied slots were also checked against the original English keyboard shortcuts.

The original screenshot comparison covered 16 reconstructed states (144 slots). The full comparison covers 376 test states and 3,384 slots. All 819 occupied slots matched their original English shortcut. The complete building test matrix is in `validation/command-cards215.json`. The tests ran on a host computer. They did not include a live Windows game session or physical Android device.

To reproduce after preparing the native engine, supply the local game archives, `rez/stat_txt.tbl` from the English patch archive, JDK 17, and a host org.json JAR.

```sh
python3 tests/verify_building_cards215.py --data /path/to/game-archives --stat-tbl /path/to/stat_txt.tbl --java-home /path/to/jdk17 --json-jar /path/to/json.jar --report /tmp/stardroid-command-cards.json
```
