# Build 242 comparisons

Run from the extracted project root after preparing the native engine as described in [BUILD-1.9.61.txt](../../docs/archive/BUILD-1.9.61.txt). Use Python 3 with assertions enabled. The PC comparison requires Unicorn 2.1.4 and the supported executable. Its SHA-256 is checked in compare236/base.py. Game data stays external.

```sh
python3 tests/run_retail242.py --only retail242 --work /external/check --core /external/data --pc-exe /external/StarCraft.exe --previous /external/StarDroid-1.9.60
```

The runner writes retail242-report.json and retail242-changes.tsv in the work directory. The latter records each changed decision with its one-based input row, fixture values, order ID or mode, previous answer, new answer and PC answer. Without --pc-exe the test uses pc-answers.txt. Without --previous the test uses the old rules in the new engine and checks their recorded digest. With --previous the runner also compiles the same matrix separately using the prepared 1.9.60 source and its own headers.

## Inputs and results

The matrix in retail242.cpp sends the same state to the host and, through pc.py, to isolated 1.16.1 routines. The PC run reconstructs actor and target state from the inputs. It checks the default action class independently. It does not use the host answer to select the PC result. The PC executable runs in a test memory image with original data tables from the supplied archives. Row order is significant. The 111,839 rows encode 259,607 decisions.

| Tag | Input fields after tag | Result |
| --- | --- | --- |
| O | Mode, actor type, status flags, current order | 189 permission bits in order ID sequence |
| C | Mode, actor type, target type, target owner, cargo flags, timer selector, target flags, raw HP in 1/256 units, actor flags, action class | Default order ID |
| P | Producer, kind, product, nominal add-on, parent type, mode, status flags | Permission bit |

A permission value of 1 means the PC routine accepted the order. Other returns count as blocked. This compares eligibility only. It does not compare localized error text. The production input list in products.txt uses 1 for research, 2 for upgrades and 3 for units or buildings.

| Changed cases | Count | How to read them |
| --- | ---: | --- |
| O, order 78 | 471 | Six newly accepted hatchery-family checks and 465 rejections |
| O, orders 19 and 167 | 4 | Floor Missile Trap under two research settings |
| O, order 93 | 12 | Four transport or bunker types under three settings |
| C, modes 5 and 12 | 54 | Queen or Matriarch with a damaged Command Center in stasis |
| C, mode 13 | 342 | Mixed cargo flags across mineral fields and gas targets |
| P, modes 13 and 24 | 203 | Unfinished placement in the secondary or primary order slot |
| P, modes 16 and 17 | 10 | Five products with an incomplete or dying add-on still linked |
| P, mode 29 | 3 | A dying lab is still in the completed count |

Some deliberately constructed states are rare or normally unreachable. These include stasis on a building, inconsistent cargo bits, manual placement slots and an incomplete add-on link without a construction job. The table tests the response to that state. It cannot establish the likelihood of reaching it. The comparison excludes the pre-existing intentional difference in Mind Control target choice covered by retail241.

## Independent controls

The test compares all rows with and without the build 242 rule bit in EUD mode and with the prior rules in normal mode. The legacy and EUD matrices must match the independently collected 241 answers. check.py stores SHA-256 values for complete normalized input and output rows. pc-answers.txt stores one PC answer per input row. The live run checks it before computing the difference counts.

The separate flows.inc test uses real engine entities. It boards and unloads a Marine on five carriers, checks Overlord capacity before the upgrade, supplies creep and forces the larva timer for all three bases, checks trap permissions, issues both Queen command paths, and advances the simulation through Machine Shop destruction. The artificial matrix itself never advances or saves a game.

The compatibility suite writes saves and replays with both sources and checks continuation, re-saving, forward playback and backward seeking. See [the test report](../../validation/retail-regressions242.json).
