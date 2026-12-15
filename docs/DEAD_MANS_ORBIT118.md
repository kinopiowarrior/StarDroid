# Dead Man's Orbit — Poker Defense

The casino is drifting above a dead world, the House wants its station back, and your only weapons are the cards it deals you. Build a fleet from real poker hands, decide when to gamble on a harder wave, and keep the shared Vault alive through 24 rounds.

**Players:** 1–4 cooperative humans. **Mode:** Brood War with EUD enabled. In the map list, use the **EUD** or **All** filter, then play in **Use Map Settings** mode; the UMS-only list filter deliberately excludes EUD maps. **Map:** `DeadMansOrbit-PokerDefense-v1.scx`. This is an original map for StarDroid test118, built using its existing EUD support. It requires the player's own compatible game data; no game graphics or sounds are included.

## Your first round

1. Select your **Dealer** in your colored corner table. The five upper pads correspond to cards 1–5, left to right. The three lower pads are **DRAW**, **PLAY**, and **PLAN**, from left to right.
2. Move the Dealer onto **DRAW** for a free five-card hand. The Dealer returns to the center after every accepted action. A hand is revealed automatically after ten game seconds if you have not drawn yet.
3. Move onto an upper pad to **HOLD** that card. Its `*` marker means it will survive a redraw. Move onto the same pad again to release it.
4. Use **DRAW** again to replace unheld cards. Your first redraw costs 2 chips; the second costs 4. You may redraw twice. Held cards remain, and discarded cards cannot return during that round.
5. Choose a PLAN if you want one, then **PLAY**. Your hand becomes a real squad, and the camera follows it to the Vault. Select and position these troops normally, including siege mode for tanks. New troops rally toward the Vault once; troops you have moved elsewhere keep their orders. At the next betting round, the camera returns to your table.

The display shows the wave, shared Hull, chosen plan, five actual cards, hand rank, redraws used, next redraw cost, and the coming House rule. `T/J/Q/K/A` mean Ten/Jack/Queen/King/Ace; `H/D/C/S` mean Hearts/Diamonds/Clubs/Spades. The team leaderboard shows each player's latest hand category, from 0 to 9. The usual mineral counter is your **chips**.

Betting lasts **60 game seconds**. If everyone plays, combat starts after a minimum of **12 game seconds**. Missing the deadline folds your hand into just one Marine; actively playing even a high card gives a larger squad. Standard StarCraft game seconds are used throughout, so a faster game speed shortens wall-clock time.

## The deck becomes your fleet

Each player receives a private standard 52-card deck for the round. Cards are unique across the original deal and both redraws. Ace can be high or low in a straight; A–2–3–4–5 is valid. A royal flush is specifically Ten through Ace in one suit.

| Rank | Hand | Squad |
|---:|---|---|
| 0 | High card | 3 Deckhand Marines |
| 1 | One pair | 2 Pit Crew Firebats and 3 Marines |
| 2 | Two pair | 4 Crossfire Goliaths |
| 3 | Three of a kind | 5 Card Shark Hydralisks |
| 4 | Straight | 4 Railgun Dragoons |
| 5 | Flush | 3 Jackpot Archons |
| 6 | Full house | 3 Heavy House Tanks and 2 Goliaths |
| 7 | Four of a kind | 2 Wild Ace Raynor Marines |
| 8 | Straight flush | 2 Royal Guard Dragoons and 2 Medics |
| 9 | Royal flush | 1 Crownship Hyperion and 1 Sovereign Archon |

These squads have map-authored health, armor and weapons. They fight through normal engine combat; their strength is not a decorative score. Your initial fleet is three Marines, a Medic and a Goliath.

Three or more cards of one suit add a bonus: **Hearts** add a Medic, **Diamonds** add 2 chips, **Clubs** add a Firebat, and **Spades** add a Goliath. Suit bonuses are based on the played hand. Troop bonuses require room in the fleet; Diamonds still pay when it is full.

Troops survive between waves. After each cleared wave, the Station gives surviving allied troops a free **pit-stop refit**, restoring their health, shields and energy. Destroyed troops stay lost. This also repairs mechanical units; shared Vault Hull still needs the paid REPAIR plan. When you already have **60 combat troops**, a played hand banks **12 + 3 × rank** chips instead of its main squad. A suit bonus can still fit, but the fleet never exceeds **64 combat troops**. A folded hand at that hard limit banks 3 bonus chips instead of adding a Marine. The Dealer and table banner are not combat troops.

After each cleared wave, a played hand earns **6 + rank** chips; a folded hand earns 3. This makes a better hand valuable even when your fleet is full. Holding a pair is a reliable way to retain a useful squad; chasing a four-card flush or straight risks its current strength. Saving redraw money can buy a Hull repair when the team needs one.

## SAFE, RAISE, or REPAIR

The lower-right **PLAN** pad cycles through three choices. Selection is free; charges happen once when you **PLAY**.

| Plan | Cost | Effect |
|---|---:|---|
| SAFE | 0 | Keep your chips and fight the ordinary wave. |
| RAISE | 4 | If a strict majority of active players raise, add two Bouncers per active player and give the entire wave 25% more health. |
| REPAIR | 8 | Restore 3 shared Hull, capped at 40. If the Vault is already full, play SAFE without charging. |

A clean raised wave, with **no Hull lost**, pays **10 chips to each bettor**, plus **2 chips to every active player**. The 10 is the payout, not 10 profit. Without a strict majority, the 4-chip bets are refunded before combat and those plans become SAFE. Ties do not pass: two raises in a four-player game are insufficient. A solo raise passes.

Insufficient chips automatically turn that plan into SAFE. Repairs are applied in player order, so if an earlier teammate fills the Vault, a later repair is not charged. Repair near full Hull can restore fewer than three points. The plan shown before PLAY is the one purchased; a committed hand cannot purchase it again.

## The House does not fight fair

Incoming gates rotate each round. Every active player contributes an enemy group; everyone defends the same central Vault, so a solo player can cover it without visiting all four gates. You can intercept enemies earlier or keep a compact mixed fleet near the Vault. Enemy contact with the small Vault breach area removes the invader and costs **1 Hull**, or **4 Hull for a boss**. Enemies that remain after the 90-game-second battle limit are charged the same way.

The upcoming rule is visible during betting:

| Rule | Tactical change |
|---|---|
| Open Table | A conventional ground approach. |
| Crossfire | Each group splits across opposite gates. A single forward army can miss the other approach. |
| Air Mail | Flyers accompany ground collectors. Keep Marines, Goliaths, Hydralisks, Dragoons or Archons ready to cover the air. |
| Overclock | Player and enemy weapon cooldowns become three quarters of their normal value. Fast damage helps both sides; exposed troops can disappear quickly. |

Bosses appear on waves **6, 12, 18 and 24**, one per active player. The Bouncer is a tough melee Torrasque; the Auditor attacks from the air; the Card Shark fights at range; and the House sends a fast melee finisher. If a boss battle is still running after 20 game seconds, an additional pair of air attackers arrives per active player from a different gate. These bosses retain their real unit movement and attack behavior.

The Vault starts at **40 shared Hull**. Zero Hull loses the match. Clearing wave 24 with Hull remaining wins. RAISE is optional; a normal victory does not require gambling every round.

## Cooperation, leaving and saves

Any combination of the four human seats is supported, including a lone player in seat four. Future wave groups and raise majorities count the current human roster. A departing player's surviving army transfers to the allied Station and continues defending; their Dealer and banner are removed. Money belonging to a departed player is not transferred. A settled challenge pays only players still present.

Cards, money, choices, shared rules and army stats depend on synchronized game state and ordinary player orders. There are no wall-clock seeds, map-specific engine callbacks or local-player combat writes. Human command timing changes the deal through a synchronized random heartbeat. This permits deterministic saves and multiplayer without forcing every new game to reveal the same hands at the same human timings.

## Build and edit the map

The editable source archive contains only original map source, documentation and the standard-library generator. It does **not** require StarCraft archives to rebuild the SCX.

From the extracted `DeadMansOrbit-source` directory:

```sh
python3 scripts/create_orbit118.py --output DeadMansOrbit-PokerDefense-v1.scx
```

For the exact machine-readable rules and raw CHK as well:

```sh
python3 scripts/create_orbit118.py \
  --output dist/DeadMansOrbit-PokerDefense-v1.scx \
  --manifest docs/DEAD_MANS_ORBIT_RUNTIME118.json \
  --contract docs/DEAD_MANS_ORBIT_CONTRACT118.json \
  --chk build-native/orbit118/map.chk
```

`create_orbit118.py` authors the CHK sections, ordinary triggers, real poker evaluator, supported EUD operations and deterministic MPQ wrapper. `orbit_layout118.py` authors terrain and references stock decorative sprite IDs. No extracted art is embedded. Change the constants and reward tables to make a variant, regenerate, and re-run native playtests before relying on its balance.

`DEAD_MANS_ORBIT_RUNTIME118.json` is generated directly from the current generator; `DEAD_MANS_ORBIT_CONTRACT118.json` documents the state machine, counters and clock. The release's source manifest hashes every packaged source file and the SCX. A clean extraction can reproduce the same map bytes with the command above.

### Technical boundaries

The map uses ordinary UMS for units, orders, money, phases, alliances and outcomes. Its EUD operations are meaningful: live card HUD writes, real unit maximum-health changes, damage and cooldown changes used by combat, live roster reads, and a deterministic two-frame trigger interval. Shared weapon changes are intentional House rules, so one player's hand never secretly changes another player's unit type.

Per-human reserved death counters are 100–151, 176–193 and 200–227. Spawned combat types are below 100; the invulnerable Dealer is type 15. Global state belongs to player eight. The generated runtime manifest contains the exact mapping and addresses. No arbitrary Windows code, native callbacks, custom DLLs, external images or client-specific fingerprint checks are used.

### License

The original map design, source code, generated scenario, layout and documentation are dedicated to the public domain under **CC0 1.0 Universal**. You may copy, modify and redistribute them. Referenced StarCraft game data belongs to its respective rights holders and is not included in this source archive or SCX.
