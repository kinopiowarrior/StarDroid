# Command cards under edited requirements — test111

Poker's Banner is an ordinary Dark Archon, renamed by the unchanged map. Its
instructions explicitly say "Mind Control to Ban Player". The Mind Control
implementation already existed; this was a command-card construction bug.

After Poker's EUD initialization, its global requirement tables permit
production and spells on units that do not normally use them. An unchanged
BUTTONSET fell back to the port's generated native card. That generator treated
every newly permitted command as a new button: Banner acquired 15 unrelated
morph entries and Plague, with Mind Control buried on a later Android command
page. StarCraft's requirements control whether an existing button is usable;
they do not add buttons to the selected unit's fixed card.

When authored requirement overrides exist, the shared EUD card path now reads
the original BUTTON rows even if that particular BUTTONSET was not changed.
Explicitly edited button sets still override their original bytes. Untouched
ordinary/native cards retain their previous path. The change is not a Poker
name, checksum, unit-name or terrain exception, and original maps are unmodified.

Poker now has five genuine Banner commands. Mind Control is enabled in slot 8
(bottom middle); the absent Feedback and Maelstrom buttons follow the map's
actual requirements. The native acceptance checks actual targeting, keeps the
five Reaver controls and Scarab card exchange, and covers both EUD timing
profiles, saves and exact replay. A separate CC0 fixture verifies a real Mind
Control ownership change, omitted-input controls and ordinary UMS behavior.
It also checks callback coverage for every retained stock button row and opens
representative Terran, Protoss and Zerg worker construction submenus.
The Java check feeds actual native card text to production NativeHud layout and
slot lookup. These host checks do not claim physical Android touch coverage.

The supplied SOLO original closes players 2–5. Their placed High Templar ban
targets are consequently absent; a real ban of another human is not claimed.
The button and casting tests are separate from complete Poker playthroughs.

The fixed-layout contract is pinned by the original 1.16.1 BUTTON/BUTTONSET data
already retained in `web/eud_stock_buttons96.h`, and the original selected-card
consumer witnesses at 0x4591F5, 0x459248, 0x45925C and 0x4592A6 recorded in
`tests/inspect_eud_buttons98.py`. Those data identify the selected layout,
conditional rows and screen positions; no Windows code is executed.

Current test drivers:

- `tests/run_poker111.py`: unchanged original Poker interaction acceptance.
- `tests/run_ums_buttons111.py`: fixed stock cards, actual Mind Control casting,
  ordinary controls, saves and exact replay.
- `tests/run_poker_card_ui111.py`: production Java slot binding using native
  Poker card captures from the successful current report.

Current pass/fail evidence is in the corresponding `validation/*111.json`
reports. Fixture maps from the casting test are regression-only and are not
included in the community map download.
