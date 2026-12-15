# UMS, campaign and lobby test build 93

StarDroid 1.1.1 UMS test 93 continues build 92. Install the signed APK over the existing app. The application ID and signing identity are unchanged. This remains a compatibility test build.

## Lobbies and map details

Non-UMS multiplayer and solo-custom slots now have a dropdown of rounded color swatches. The twelve choices use the imported classic palette. Active players cannot share a color. Hosts can arrange slot colors; joining players can change their own color. Choices synchronize before starting and remain locked during countdown, play and saved-match resume. UMS continues to use the map's authored colors.

The former F1–F4 labels mean Force 1–Force 4: groups defined by the map, not keyboard function keys. The interface now spells out those labels.

The extra Map information buttons are removed. Press the map thumbnail to open the existing translucent, themed popup containing the enlarged minimap and scrollable description. Main selection screens remain free of description text. The themed import progress/result popup remains in place.

## Larger UMS games

New UMS games allow up to **3,400 units**, with larger sprite, image and order pools. Melee and campaign games retain their classic 1,700-unit allocation. Unit references, selections, queued commands, cargo, snapshots and replay commands use generation-aware extended references so units above the old limit can be controlled without confusing a reused slot with an older unit.

The uploaded Lurker Defense map can now create its chooser. Start a **new UMS match** to use the larger capacity. Loading an older save preserves its original classic allocation limit. Map descriptions warn about authored populations above 3,400 without rejecting the import solely on that count. The uploaded map still has a separate terrain limitation that blocks later runner progress; details are below.

## AI and campaign scripts

Stock AI now handles expansion towns, `get_oldpeons`, and compact/wide `creep` placement. Expansion threads retain their own town, workers and local construction counts through saves; expansion depots consume normal resources and require normal construction. Creep-placement mode selects legal compact or perimeter placements; it is a compatibility heuristic, not a claim of exact retail frame-by-frame placement.

Zerg skirmish computers now request defensive colonies and morph them into Sunkens and Spores with normal prerequisites and resources. Previously, the macro plan did not request colonies at all.

The campaign ambush correction addresses the original mission triggers, including waiting burrowed units that were incorrectly classified as busy spellcasters. Units created buried initialize their buried sprite pose, and computer ambushers emerge before attacking. The original missions and their trigger bytes are used for validation; synthetic spawn/order tests alone were insufficient to reproduce the reported problem.

## Validation

- [Capacity and migration](UMS_CAPACITY93.md): 14,678 candidate checks plus independent source-92 save and classic-replay fixtures.
- [AI](UMS_AI93.md): 59 focused checks and both SpecialForces Kerri World and MP2 advanced 24,000 frames without an AI error. Dedicated fixtures cover paid expansion depots and worker transfer for all three races; the two community runs did not reach an expansion town.
- Lobby setup/network tests passed 218 checks, existing room tests passed 84,832, and encrypted eight-peer socket checks passed 23,906. These are desktop sockets, not two-phone radio sessions.
- Original-art menu tests passed 11,279 layout/input checks. Final native color tests passed 120 live palette, save, replay, seek and multiplayer snapshot checks.
- Both ARM64 and x86-64 libraries were rebuilt. Android Java/DEX packaging, the existing signing certificate, unchanged bundled-map assets, and 16 KB ELF/ZIP alignment are verified.
- Reconstructing from the pinned upstream archive and ordered patch stack reproduces all 429 prepared engine files and both generated native source files byte-for-byte.

## Community maps and retained behavior

The same forty randomly selected community maps from build 92 were retested on this build: **33 runnable smoke passes**, four exact EUD-memory rejections and three exact extended-owner rejections, with no remaining unclassified engine gap in that bounded sweep. Both previous AI failures now run. Twenty-four maps reached the 6,000-frame ceiling, nine had earlier scenario outcomes, and 32 verified save continuation. No additional downloads are counted: the prior cumulative total remains **95 distinct downloaded community maps**, plus the separately supplied Lurker map. See [the corpus guide](UMS_CORPUS93.md) and `validation/ums-corpus93.json` for provenance, hashes and individual results.

[Deeper ordinary-command progression](UMS-PROGRESS-93.md) also verifies saves and every-frame replay parity in these unchanged maps:

| Map | Frames | Recorded combat kills | Outcome |
| --- | ---: | ---: | --- |
| EclecticDefense_v1.scx | 11,656 | 232 | Natural defeat |
| Lurker Defense SOLO 1.37.scx | 30,000 | 0 | Still ongoing |
| bsxpGG8j-Maze Defense_.scx | 4,277 | 26 | Natural defeat |

Lurker's chooser, Easy vote, ordinary training/morphing/burrowing, worker resource returns and authored spawn counter are covered. The run identified a separate remaining limitation: **540 terrain entries exceed the supplied Twilight CV5 table**. The fallback creates a barrier at the first runner transition, so runners accumulate and the spawn counter stops at 11. Later combat and level completion remain blocked in the tested setup. The same barrier exists in a unit-free build 92 baseline, so it is separate from the capacity change. See the progression guide and `validation/lurker-terrain93.json`; interpreting these extended/invalid tile values needs verified reference behavior.

[Original campaign-trigger validation](../validation/campaign93.md) exercises four ambush events across the three reported missions, plus all nine burrowable unit/hero types, silent initial poses, normal commanded sounds and saved continuation. These controlled encounters retain the actual authored triggers; they are not full mission playthroughs. Existing trap checks also pass, without a new trap-specific production change.

[Hallucination and rescue validation](REPORTED_STATUS93.md) confirms natural lifetime decay in the sprite bar and selected-unit HUD, and preserved rescue colors for ordinary units, heroes and turrets. Those earlier fixes did not require further production changes. The final retained regressions also pass the exact bundled lights/stacking and carrier/text labs, all 228 unit-name overrides, player-wide research and upgrades, Drone selection after cancellation, trigger flow, classic/native replay admission and all 24 uploaded-map Ogg recordings. Historical build 92 reports remain unchanged.

## Compatibility and test scope

All multiplayer participants must use build 93. Simulation/replay compatibility is **92**, room protocol is **68**, and save schema is **6**. Schemas 1–5 remain readable with their original allocation limits. Native replays from different simulation versions are rejected. Classic replay references keep their original wire format.

EUD memory compatibility remains deferred. Extended player-owner tricks remain unsupported. Passing a bounded simulation or a natural defeat is not a completed winning playthrough. Desktop/native and Java checks do not replace physical Android touch, audio, Bluetooth or Wi-Fi Direct testing.

The downloaded community corpus and original game archives remain external test inputs. No extra downloaded maps are bundled. The existing five UMS test maps and Weave remain for testing, along with their license files.
