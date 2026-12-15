# test114 implementation notes

Continues the exact delivered test113 source. This release corrects map classification, simplifies the map setup popups, moves multiplayer expansion selection before Player ID, and hides campaign commands forbidden by the current scenario.

## Map browser and setup

Blood Bath uses the original Blizzard melee triggers, which differ from later StarEdit defaults. Both forms are now recognized by their conditions and actions, without filename exceptions. The UMS filter excludes EUD maps; unreadable or uncertain maps remain available through All maps and Unclassified. Installed test113 catalog entries are reindexed once without losing their import dates.

The browser button is named List options. List options, Match Options and EUD options use the same translucent background and border as the thumbnail information popup. Launchers and controls inside these popups have no highlighted letter shortcuts. The ordinary Import button still opens the same map/ZIP importer.

Match Options is available only for matches that do not use map settings. UMS and EUD matches hide it; EUD maps keep their EUD options button. New UMS selections use classic Match Options instead of inheriting hidden melee preferences. Returning to melee restores saved preferences. Existing saved matches and replays retain their recorded choices.

Expanded larva selection explains its scope and presents two choices vertically: up to three larvae from the selected Hatchery, or up to twelve across the player's Hatcheries. SC2-style morphing remains a separate setting. The redundant EUD automatic-language and unavailable-hero messages are removed. EUD Korean decoding itself remains unchanged.

Multiplayer now follows expansion selection, Player ID, then the connection screen. Cancelling expansion selection stays on the main menu. Single-player and introduction navigation retain their existing behavior.

## Campaign command visibility

Stock command cards distinguish scenario restrictions from temporary unmet requirements. Forbidden production, research and abilities are hidden; permitted commands can remain grey while waiting for resources, research, prerequisite buildings or another Templar. Special transformations such as Archon/Dark Archon, Stim and Siege now follow this rule. Existing supplied equipment and reverse/cancel actions remain usable. Explicit map-authored EUD button conditions retain authority.

The current campaign gate loads every stock mission's scenario rules and checks command cards against those rules. This is an availability audit with targeted native scenarios, not a full campaign playthrough.

## Compatibility and validation

Android version code is 114; version name remains 1.1.1. Replay engine 113, Nearby 113, Room 82 and save schema 22 remain unchanged because this release adds no serialized simulation fields or command formats.

The current gates are listed in `tests/release_plan114.json`. They cover real Blood Bath metadata, persistent filter migration, popup rendering and callbacks with all five interface languages, multiplayer navigation, campaign command availability, and retained Korean text, prerequisite and UMS save/replay/lockstep regressions. Production Java layout methods run with original game fonts on a host graphics adapter. Physical Android and two-phone radio tests are not claimed.

The unchanged test111 community map pack retains its earlier evidence. Keys Movement, Bounce Ball, arbitrary Windows/DLL execution and the prior documented EUD limits remain outside this cycle. The historical source, tests and validation remain available unchanged.
