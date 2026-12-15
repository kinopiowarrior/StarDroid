# Stock decisions and dialogue in build 240

Run from the extracted source root on Linux with the user's game archives. See BUILD-1.9.59.txt for the toolchain and the complete regression command.

```sh
python3 scripts/prepare_native.py
python3 tests/run_retail240.py --only retail240 --core /path/to/game --work /tmp/compare240 --pc-exe /path/to/StarCraft.exe
```

The optional PC comparison needs the supported 1.16.1 executable and Python Unicorn 2.1.4. The executable is checked by SHA-256. The test runs selected x86 functions with matching units and data. Without the executable it still checks the host engine against the recorded decisions. STARDROID_TEST_JOBS240 controls concurrent test groups from one to four, default two. Every scene runs in its own fork of the initialized map.

## Scope

The 9,583 IDs come from the build 239 case register. They represent eight shared behaviors. A case can have several associated positions and controls. The test runs every recorded row in the eight datasets below. A hyphen in the ID column indicates an additional trial, which must also match. The file expected.txt has three fields separated by vertical bars. They contain the dataset, ID and numeric inputs, the historical result and the reference result. The previous result for a second caster only covers its first decision. The updated test also checks its decision after the delay expires.

| Dataset | Scenes | IDs | Check |
|---|---:|---:|---|
| late | 4,466 | 502 | Initial validity, actual launch and charge in units of 1/256 energy |
| same | 208 | 103 | Launch, second caster before and after the owning player's update, different-owner controls |
| speaker | 385 | 77 | Speaker flash, ping, coordinates and native duration |
| states | 7,392 | 442 | Visible, undetected, dying, invulnerable, frozen, hallucinated and allied units |
| edge | 1,608 | 187 | East and west search boundaries |
| pairs | 7,688 | 1,922 | Two regular targets, both tie orders and two closer controls |
| bonus | 25,400 | 6,350 | The same geometry with at least one special unit |
| solo | 920 | 0 | One full-health candidate in the center of the search range |

## Evidence and limits

- Selection uses the PC dispatcher at 0x4A13C0. We observe order ID and target at 0x4752B0 or 0x475310. Four combinations of seed and randomization flag must agree. Host Guard without a target is normalized to no decision. Target indices identify the first or second candidate. A decision need not result in a legal cast.
- Launch uses 0x492140 and 0x492850 with an existing order. The fixture checks the energy charge before the animation can release a projectile. Other fixtures exercise human orders, altered targets and distinct computer owners.
- For the second caster the PC test observes the different decisions on either side of the per-player reset. The separate timer comparison runs 400 updates at each of two elapsed-time settings through 0x4A2AAD and 0x448920. It skips unrelated economy work. The host checks the saved phase, continued updates, old rules and EUD bypass.
- The transmission comparison covers the lookup starting at 0x4C794E and observes the ping at 0x4A34C0. It checks the brief interval between a kill and removal from the spatial index. No specific campaign mission is assumed to hit this timing.
- The functions run on prepared scenes. These tests do not play through the PC game, an Android device or a multiplayer session. They do not measure how often a particular situation occurs.

