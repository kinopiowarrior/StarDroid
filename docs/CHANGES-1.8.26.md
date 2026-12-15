# StarDroid 1.8.26

- Polishes Remastered results frames using the original imported artwork, including corners, tab borders and panel edges.
- Adds bounded EUD compatibility used by Poker Defense 7.1.4: missing order-data columns, signed unit values and session metadata.
- Keeps older EUD saves and replays on their original behavior instead of silently changing their trigger results.

For `[EUD]Poker Defense 7.1.4.scx`, start a new game with **Use Map Settings** and
select **Modern timing** and **64-bit wireframes** in the EUD options. Keep
**Continue after EUD errors**
off. Loading an older saved attempt keeps the earlier engine behavior and does
not enable the new support.

Poker Defense 7.1.4 is **not yet playable**. It now reaches Poker Start and draws
all five first-hand cards, then stops at frame 576 on an unsupported write to
CUnit+0x94: the map changes a live Zealot’s button set from 77 to 37. Supporting
that per-unit button-set override requires broader compatibility work. No
skipped-error workaround is enabled.
`validation/poker168.json` records the exact tested paths. The uploaded map is
not modified or bundled.

Multiplayer now requires matching build 168 peers. New saves use schema 26 and
retain the active EUD compatibility mode; schemas 1–25 remain readable. Replay
engines 160/161 remain admitted with their earlier behavior. No game-data re-import
is required.
