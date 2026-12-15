# Use Map Settings test build 89

This is the **1.1.1 UMS test build** (Android version code 89), based on StarDroid's native OpenBW engine. It adds an explicit Use Map Settings mode for classic custom scenarios. It is a compatibility preview, not a claim that every UMS map works or that full EUD compatibility is available.

## Playing a scenario

Import a `.scm` or `.scx` map, choose **Use Map Settings**, and use one of the map's human player slots. The scenario supplies its computer slots, fixed races, forces, alliances, placed units, custom statistics, technology restrictions and triggers. Some scenarios require more human players or an in-game difficulty/hero/faction choice before gameplay starts. Nearby multiplayer uses the same scenario rules on every peer.

Three unchanged custom scenarios are included:

| Map | Author | Players | Purpose |
|---|---|---:|---|
| Eclectic Defense v1 | Alexandre Coderre-Chabot | 1–6 | Defense waves, seven factions, four difficulty choices |
| Terran Obstacle Course v1 | Alexandre Coderre-Chabot | 1–7 | Cooperative recruitment and obstacle progression |
| Zerg Obstacle Course v1 | Alexandre Coderre-Chabot | 1–7 | Cooperative morphing and obstacle progression |

These maps are licensed **CC BY 4.0** by their author. Source: <https://acodcha.github.io/sc>. License: <https://creativecommons.org/licenses/by/4.0/>. They are included unchanged, without implying the author's endorsement. See **Bundled map credits** in Custom Game and the source bundle's [attribution](../app/src/main/assets/ums/ATTRIBUTION.md), [manifest](../app/src/main/assets/ums/manifest.json) and [full license](../app/src/main/assets/ums/LICENSE-CC-BY-4.0.txt). The maps contain scenario data and require the player's original game files; no original game artwork, audio or core archives are supplied by this map bundle.

## Scope and known limits

- Classic trigger conditions/actions, per-player waits, counters, switches, custom unit creation/properties, orders, resources, objectives, countdowns and leaderboards run through the scenario runtime. Map-requested AI scripts are used; UMS computers are not automatically assigned StarDroid skirmish build scripts.
- Map import retains complete original archives, including custom sound files. Briefings and scenario text use the imported map's strings. Extended string tables and bounded protected-CHK section layouts are recognized. That does not guarantee support for every protection technique or extension.
- **EUD memory triggers are unsupported.** Detected active memory-trigger records are rejected with an explicit explanation. A map passing this check is not automatically proven compatible: custom AI scripts, timing assumptions, map-specific mechanics and multiplayer requirements can still expose differences.
- Save/load, nearby lockstep and replay/seek are covered by the automated tests below. Full frame-for-frame equivalence to Blizzard's original engine has not been established.
- Classic `.rep` files contain `scenario.chk`, not a map archive's external/custom WAV files. Replays preserve map-specified transmission timing, but custom replay audio may be unavailable. Footerless UMS replays infer network mode from multiple occupied human slots; StarDroid recordings preserve that mode explicitly.

## Existing saves and replays

The simulation compatibility ID is now **88**. StarDroid replay files with an older engine footer are intentionally refused with “recorded with a different version of the app”; their files are not deleted. This avoids presenting a changed simulation as an accurate playback. New recordings support melee, free-for-all and UMS. Accepting a classic replay format does not establish compatibility with all original or Remastered recordings.

New saves use **schema 5**, which includes scenario mode, network mode and per-player scenario presentation state. The reader retains support for schemas 1–4, subject to the existing same-map/game-data and mode checks. Loading an older save uses the new engine's rules; identical continuation to the older app build is not promised. A schema-5 save cannot be opened as a different UMS/network mode.

Nearby rooms use protocol **64**. All players should use this same test build.

## Map corpus

The local test corpus contains the three bundled maps plus these archived variants. The following downloads are **not distributed in the APK or source ZIP** because redistribution permission was not established. Public download availability was not treated as a license.

| Exact downloaded filename | Test category | Version/credit caveat |
|---|---|---|
| `2002 Turret Defense Final.scx` | Tower defense | Final; in-map CentauriBoy credit |
| `Yoon's Classic Turret D.scm` | Tower defense | [Ghost]Yoon; Excalibur restoration; vikingo[matrix] edit |
| `Sunken Clock Defence v1.2.scx` | Tower defense | UnholyUrine / UnholySpecies |
| `Sunken Colony Defense!5-Way.scm` | Tower defense | Golden_LaRcHyS_; edits by {SLY}white_wolf and canadianpsycho |
| `Defend the Temple (Final).scm` | Cooperative survival | GalaxyGod; modified by Pillowhead |
| `Marine Special Forces 7.0b.scm` | Cooperative RPG/survival | This variant credits Godsong1 for cheat corrections; original author not independently established |
| `Temple Siege v1.4.scx` | Team arena | UnholyUrine; terrain MNeox / ClanOrig |
| `Aeon of Strife 1.2.scx` | Team arena | Totallydestructionrabbit; this variant cites Warcraft III inspiration, not the original historical Aeon map |
| `Diablo RPG vGold v2.6.scx` | RPG | Filename says v2.6; internal title says Gold-Version 3.00 |
| `EndWar2014.scx` | EUD rejection fixture | Author documents StarCraft 1.08 EUD requirements; not a classic playability target |

Archive source: [un1maginative/bwmapdb](https://github.com/un1maginative/bwmapdb), pinned revision `5d841cbea3b5d3907ccccad10dbb4520984bc974`. EUD fixture: [charleschwang/SC-UMS-Maps](https://github.com/charleschwang/SC-UMS-Maps), pinned revision `00baf1dfb2064e60ab527d3aa8177d077283b2dc`. Bundled scenarios: [acodcha/sc](https://github.com/acodcha/sc), pinned revision `54109af113a1360011953f00b5970b7044828377`.

These are representative classic map families and specific archived variants, not a quantitative popularity ranking. Loading, parsing or running a map for a finite time does not mean the map has been completed.

## Recorded validation

Reports include source/input hashes so results can be checked against the final build. A changed native source requires the relevant tests to be rerun.

Replay and save reports were regenerated on 2026-10-29 at 12:37 UTC after the final live-unit trigger counting fix. Both runners were rebuilt; all 104 captured native source/patch/test inputs remained unchanged throughout execution. The reports include their exact source and executable SHA-256 hashes.

- [UMS replay regression](../validation/ums-replay89.json): 156,246 checks; fourteen UMS playback cases of up to 1,800 frames, including defense victory at frame 1,441. Coverage includes per-frame simulation/state parity, forward/backward seeks, command boundaries, per-owner waits, nonzero spawn properties, objectives/leaderboards, neutral-race humans/computers, User Select starting units, two-human network mode, footerless files, protected CHK layout and reload fallback. Viewpoint changes route scenario text/objectives/mute state correctly, and seeking discards stale presentation events. Existing 2,200-frame AI melee and human-only classic replay cases and malformed-file rejection also passed. These are original synthetic scenarios using caller-owned game data.
- [Map/import regression](../validation/ums-map89.json): metadata parsing across all 13 downloaded maps; bounded sections and strings, sparse slots, forces/races, UTF-8/legacy strings, custom settings and EUD detection. Bundle copying verifies unchanged hashes and attribution metadata. Existing large-collection import/deduplication/traversal checks also passed.
- [Scenario presentation regression](../validation/ums-presentation89.json): 48 Java checks for strings, protected sections, briefing ownership, portraits, bounded leaderboards and Draw presentation.
- [Lobby/setup regression](../validation/ums-setup89.json): scenario setup and nearby-protocol checks; see the report for exact cases.
- [Save/campaign regression](../validation/ums-regressions89.json): schema 5 graph/state roundtrip, fresh-process write/read, legacy schemas 1–4, pending trigger waits, incompatible UMS/network mode rejection, and malformed/wrong-map rejection. A targeted test of the production Dunes SuiR targeting policy also passed. Original Into the Darkness/Dunes mission continuation could not be rerun because the caller-owned campaign archives are not present; this is not a full campaign validation.

Native external-map playthrough results and final APK/device status are recorded separately. No complete campaign, complete external UMS corpus, physical Android device session or original-engine parity is claimed by the above host reports.
## Final build 89 verification

The signed APK contains both ARM64 and x86-64 libraries, version code 89, and the three licensed maps with their original hashes. Its signing certificate matches release 1.1.1. Android SDK signature and 16 KB ZIP-alignment checks passed; Android lint reported no errors. See [build evidence](../validation/ums-build89.json) for hashes and remaining device-test limits.

- [Native integration](../validation/ums89-integration.json): 1,542 checks cover five defense waves and 40 actual combat kills, victory at frame 1,441, a move-command defeat, exact replay/save continuation, 2,400-frame cooperative lockstep, and recycled ground/flying units.
- Twelve real standard maps passed bounded simulation/render/save sessions. Eleven reached 6,000 frames; Sunken Clock reached its scripted defeat at frame 4,089. The EUD diagnostic map was explicitly rejected. These results do not claim a completed winning playthrough.
- [Extended sessions](../validation/ums89-extended.json): Temple Siege and Marine Special Forces each ran 24,000 frames; Eclectic Defense reached scripted defeat at 10,872 after ordinary faction/difficulty selection and production of 40 Marines. Temple Siege kept an idle opposing human so its initial no-opponent victory would not short-circuit the test; its human hero-selection path was not completed by the test.
- [Trigger/clock/orders tests](../validation/ums-native-triggers89.json), [map-data/count tests](../validation/ums-native-mapdata89.json), [network tests](../validation/ums-network89.json), and [render tests](../validation/ums-render89.json) passed. The rendered UI checks use the production Java renderer on a desktop adapter; they are not physical Android screenshots.

Original-engine behavior for every editor/protection variation is not established, including unusual reciprocal add-on/Nydus linking records. Full original campaign continuation tests also require campaign archives unavailable in this test environment; existing targeted Dunes and save regressions passed.
