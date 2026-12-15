# StarDroid 1.9.64 · normal Android build 245

## Changes

- Corrected last-hit damage and kill credit when an incoming projectile reaches a self-destructing unit before its death order runs. A repeated hit cannot grant a second kill.
- Corrected Infested Terran movement and facing when the original data has no attack animation. A bounded wait and turn sequence replaces the previous movement script only for the recognized classic data. Ordinary animation offsets and earlier save behavior stay intact.
- Corrected group morph priority. PC 1.16.1 charges orders that fit the mineral and gas budget in selection order. Supply settles as units update. Excess orders refund their costs. A local supply warning is issued when that check fails.
- Preserved preplaced neutral door slots on blocked terrain. Reusing a slot too early could change the identities of new workers and subsequent selections.
- Added classic One on One replay admission with participant and game-type checks. Added bounded handling for unused string offsets and incomplete duplicate directories on competitive maps. Retained checks for the title, block sizes, checksums and trailing data.
- Added detection of pre-extension zlib recordings with classic tags and optional display-name tables. Unsupported AI recordings still require the correct AI configuration.
- A narrow legacy two-human One on One case can contain a rejected request for a cheat. The loader preserves the event timing without enabling the cheat. Other cheat commands remain unsupported.
- Corrected two LAN test assumptions. The host's simulation slot is negotiated, and process launch order does not guarantee which peer gets the first identifier.

## Results

| Comparison | Result |
| --- | --- |
| Controlled PC runs | 1,179 sequences and 394,113 post-initialization frames on three maps. All tracked values matched. Version 1.9.63 differed in 21 sequences and 1,761 frames. |
| Group morph command | 24 PC cases covering resource limits and both selection orders. Also checked the 199 to 200 supply boundary with a two-unit egg. |
| Human replay loading | 17 of 17 played to completion twice with identical native traces. The earlier release could play three of these. |
| Desktop replay comparison | 2 of 17 matched on every tracked frame. 173,664 of 415,254 frames agreed across all three checks. |
| Network | Nine loopback sessions passed. The five sessions reporting full sync comparisons showed zero mismatches across 2,210 desktop frames. Separately checked 1,389 recorded provider packets and 69 Windows sync records. |
| Earlier regressions | All 32 suites passed before the final morph adjustment. This included the 2,443 open-field cases and 66 campaign checkpoints. After the adjustment the new release checks, save and replay compatibility, supply checks, controlled terrain runs, complete replays and LAN sessions were repeated. |
| Android package | Android 8.0 and later, ARM64 and x86-64. The signature matches 1.9.63. APK v2 and v3 signatures and 16 KB alignment were verified. |

The old release, the intermediate test build and the final build are distinct. On The Fortress an intermediate replay reader could play the match with 963 unresolved selection references. Preserving the map doors reduced that count to one. The final morph adjustment reduced the total number of mismatched frames against SC4J-SCR from 264,617 to 241,590, and the number of missing selection references from 18,601 to 17,492. Unresolved selections include ordinary deaths and delayed input. A single earlier difference may affect thousands of frames.

## Compatibility and open work

Save schema 60 reads earlier schemas. New engine and StarDroid room versions are 245. Existing StarDroid recordings and saves preserve their previous simulation behavior. Keep native StarDroid peers on the same build.

The PC comparison executes the original 1.16.1 x86 routines from controlled openings. The full-match reference is a separate headless SC4J-SCR engine with classic archives. There is no full-match retail PC trace or physical Android-to-Windows session in this audit. Android lint and on-device rendering and audio tests were not run. AI and UMS/EUD were outside this pass.

The earliest remaining desktop differences include a neutral critter at frame 8 on Polypoid and a Dragoon at frame 6,427 on The Fortress. The latter had a different position for a short interval. The 144 controlled critter tests matched the PC routines. A desktop discrepancy alone does not establish which simulation is correct. See tests/compare245/README.md and validation/games245.json for reproduction details.
