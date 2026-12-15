**Independent integration audit — test118**

Reviewed on 2026-11-02 against the exact delivered test117 source. No blocking issue remains in the requested scope: imported patch-data identification in App Options and the original one-to-four-player Dead Man's Orbit map. This review covers source, current validation receipts, native and Android presentation captures, and the signed APK and source package.

| Area | Verified evidence |
| --- | --- |
| Patch identification | 1,132 checks across 41 scenarios and nine interface languages. The actual active archive is fully hashed; two exact known fingerprints display `1.16.1-compatible`. Unknown, missing, unavailable and changing data remain explicit. Tests exercise the production detector and extracted Activity method, including same-size replacement, import/storage changes and stale callbacks. |
| Poker rules and rewards | An independent oracle enumerates all 2,598,960 distinct five-card hands. The map's actual evaluator passes 2,206 input-card fixtures covering all ten categories. Separate diagnostic hand fixtures exercise every normal PLAY reward, including heroes and suit bonuses. |
| Ordinary gameplay | All 22 native acceptance cases pass. Ordinary commands complete all 24 waves with one, two, three and four players, ending with 13, 26, 33 and 40 Hull respectively. A lone player in seat four wins with 27 Hull. These runs contain no injected cards, money, armies or outcomes. Unattended play loses on wave nine; evacuating the defense through ordinary orders loses on wave six. |
| Controls and economy | Actual Dealer movement verifies all five HOLD paths, one-shot inputs, redraw costs, held/discarded cards and duplicate PLAY prevention. Explicitly labeled fixtures check troop-cap boundaries, repair costs and limits, strict-majority wagers, refunds and once-only settlement. Refit preserves surviving units and their orders; real leave commands update scaling and rescue the authored army types, including sieged tanks. |
| EUD behavior | Runtime checks establish actual weapon damage, Medic healing, enemy health scaling, owner-isolated card text, supported map admission and synchronized game-second timers. The full runs use strict error handling without recovery or unsupported graphics fallback. |
| Saves and multiplayer | Mid-hand and mid-wave snapshots restore exactly and produce matching 400-frame continuations, in solo and sparse network contexts. Four-player and sparse-player viewpoints agree every frame over 2,000-frame command-stream runs. Recorded solo wins/losses match replay hashes every 32 frames and at the final state; this is not an every-frame replay comparison. |
| Presentation | 376 checks cover seven exact native snapshots rendered at 100%, 125% and 150% text size, producing 21 composites. All 47 wrapped briefing lines become visible. The final initial, held-hand and repair layouts were also inspected: cards, costs, plan, timer, hints, Dealer name and command card are readable, and the eight table pads remain clear of the console at the default battlefield zoom. |
| Baseline compatibility | Six genuine test117/schema22 save contexts restore and match their 240-frame future traces. Genuine test117 replays retain frame/seek parity. Production host/guest callback tests accept compatible test117 peers and reject incompatible test116 peers. The retained ordinary UMS gate passes 1,542 checks. |

All five feature receipts were independently revalidated against their current source, input, executable and generated-adapter hashes. The HUD receipt is bound to the exact native producer receipt, its complete 22-file capture inventory and the delivered SCX. Diagnostic card/economy/combat fixtures are separated from the ordinary full-playthrough evidence. The full-play strategy uses visible cards and resources, normal redraw/PLAY/PLAN movement, and repairs; successful automation is not a human balance or enjoyment playtest.

The source package retains all 4,559 baseline paths without removals. All 4,133 checked historical test, validation, patch and numbered-note files and all seven pre-existing bundled maps remain byte-identical. The snapshot hashes and changed-file inventory agree with the ZIP. No original game archives, signing keys, toolchains or private work directories entered the source package. The four packaged native libraries match the APK and signed-build receipt.

The packaged source was independently extracted into a new temporary directory and reconstructed using its own `scripts/prepare_native.py`. All 494 prepared engine files, 183 patches and two generated wrappers match the frozen reproduction receipt. Native simulation source remains identical to delivered test117; the prepared engine does not depend on private edits.

The standalone six-file map-source ZIP was separately extracted and run with Python alone, without game archives or private helpers. Its inventory and file hashes match the source manifest, and it recreates the exact 380,338-byte map. The map is original authored scenario data and source; stock game artwork is referenced rather than embedded. The earlier protected Poker map and its disabled-slot safe copy are separate, unchanged work.

Map SHA-256:

`2a7a34c5cff933e864e3ed4b89b192703af239ae774632d98673858c5f395dd0`

Standalone map-source ZIP SHA-256:

`2b22b874b56116ed186662e73cdfb0c76a1338278d2e50cbddfb41e7afe7efaf`

The APK was independently checked with Android signature, alignment and manifest tools. It identifies `org.openbw.androidtest`, version code 118, version name 1.1.1, minimum SDK 26 and target SDK 35. Signature verification and 16 KiB alignment pass. Both ARM64 and x86-64 libraries match their receipts. The DEX contains the new detector, label and archive fingerprint. The signing certificate matches delivered test117:

`40e172ca11ff8be42888388f51b94ffb824382dce5235c5f1bd5683b4bb8876e`

APK SHA-256, 10,657,597 bytes:

`d27d6ad32b6059f087ee64b62f52148da4879cc9f184d9cc7d7e385dc7eff81b`

Only the Android application version advances. Replay engine 117, Nearby 117, Room 85 and save schema 22 remain unchanged. Patch identification describes imported data compatibility; it does not infer an exact Windows executable revision from an MPQ. The known archive evidence and decoded-member comparison are documented in `patch-version118.md`.

This is targeted host validation. Android presentation uses production parser, font, HUD, message, hint, timer and briefing code through an AWT adapter; it is not a physical-device GPU or touch test. Animated portraits, unit wireframe bitmaps, minimap, control-group buttons and the scenario leaderboard are not reconstructed in those composites. Enlarging the battlefield zoom can require panning; no all-controls-at-every-zoom claim is made. Native command-stream tests do not establish live two-phone radio behavior. Original Windows StarCraft, other EUD clients, full community/campaign playthroughs, authentic CJK installations, arbitrary Windows/DLL execution and Remastered graphics retain their documented limits. Historical corpus evidence is not promoted to a new full-corpus pass.

The final source archive checksum belongs outside this contained note in `SHA256SUMS118.txt` and the package receipt. The final repack must retain this note byte-for-byte and pass the same snapshot, receipt, library and artifact checks.
