# Packed EUD session word in test100

Test100 exposes the readonly DWORD at `0x57F1E0`. The unchanged original **EUD Bounce Ball II 0.8** reads this packed word during startup. The implementation combines four independently identified bytes; it does not return a blanket zero for an unknown address.

| Offset | Retail field | Native projection |
| --- | --- | --- |
| `+0` | `BWGame::__unk_f0` | Initial zero byte; persistent writes remain unsupported. |
| `+1` | `activePlayerCount` | Initial human participants whose current native controller remains occupied. Computers, neutral slots and departed players are excluded. |
| `+2` | `consoleIndex` | The executing trigger owner's initial recorded race. |
| `+3` | `isCustomSinglePlayer` | One for solo custom UMS, zero for network sessions. |

The original executable obtains the count from the third output of Storm's `SNetGetNumPlayers`, ordinal 109. The portable engine has a synchronized participant roster instead of a Storm connection table. Its count follows that roster and recorded departures. This does not claim full Storm behavior, spectator counts, or separate connected-versus-defeated observer lifetimes.

The retail console byte is selected at match initialization from the starting local player's race; retail replay instead selects Terran. EUD playback in this port reconstructs the recorded live session. It therefore supplies each executing trigger owner's initial console race independently of the device's local player or selected replay viewpoint. Later mutations of the live player race do not change this initialized console view. This is the same deterministic context policy already used for EUD local-player reads, rather than a claim to emulate retail's viewer-local replay UI.

The unknown first byte is zero in the pinned executable's initial mapped image. The static inspector finds no direct instruction reference to its exact address, but this is not proof of all possible indirect data flow. The adapter exposes only that initial readonly value. It does not classify the byte as unused or permit arbitrary persistence there.

Legacy masked and subtract/restore reads use the existing readonly shadow. They must restore the complete word before a trigger pass ends. New map initialization, saved continuation and replay derive the same word from already serialized canonical state; no new saved fields or schema were added.

## Verification

`tests/inspect_session100.py` verifies the pinned 1.16.1 executable, eight instruction sequences, the Storm DLL import ordinal, the pinned BWAPI `BWGame` layout and Storm declarations. It also identifies all six unchanged original Bounce Ball startup conditions. The executable is inspected as data and never run.

`tests/run_eud_session100.py` exercises all eight trigger owners and all three console races, solo and network participants, current-race mutation, viewer changes, departed and computer controllers, masked and destructive readers, rejected persistent writes, saved continuation and exact replay viewpoints under Classic and Modern timing.

The final frozen-source run passed **34,080 checks**, four timing/session combinations, **1,120 saved-continuation frames**, and **3,600 exact replay viewpoint frames**. Its `validation/eud-session100.json` receipt records stable current source hashes. These are host tests; they do not imply physical Android or full original-map playthrough testing.

`tests/create_eud_session100.py` generates an original CC0 map. Its actual triggers verify owner-local race, read and restore the packed word, and record participant-count and solo/network conditions. The native harness supplies movement and a recorded remote-player departure; those actions are not automatic map events.

The original Bounce Ball archive advances past the session-word read. Its next observed startup gap is a read at the virtual archive handle base `0x30000000`. That is a distinct archive-metadata gap; passing the session guard is not a completed map test or playthrough.

Sources are pinned in `validation/eud-session-reference100.json`: [BWAPI BWGame](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWAPI/Source/BW/BWGame.h), [Storm declarations](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/Storm/storm.h), and [Storm ordinals](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/Storm/storm.def).
