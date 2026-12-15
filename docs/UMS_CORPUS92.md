# Random community UMS corpus 92

Forty additional archives were downloaded from https://scmscx.com on 2026-10-29 UTC. All 40 differ by SHA-256 from the 55 maps in the previous 89/90 corpora. There are now 95 distinct downloaded community archives: 13 from build89, 42 from build90, none added in build91, and these 40 from build92. The separately supplied user map is not included in that downloaded count. The new archives total 13,237,568 bytes. Map bytes and extracted media remain under ignored `build-native/ums92-maps/`; they are not bundled into the source release or APK. Public availability is download provenance, not a redistribution license.

## Reproducible selection

The pinned manifest is `tests/ums_corpus92_sources.json`. The public default-sort search reported 352,672 results. Python `random.Random("StarDroid-UMS92-2026-10-30")` selected four page offsets with `sample(range(total_results - 300), 4)`: 73882, 149931, 350952 and 112195. Each page had 300 rows. IDs were deduplicated in insertion order into 1,013 candidates, then shuffled with the same RNG instance.

In shuffled order, candidates required more than three triggers, a human slot (owner code 2 or 6) among the first eight players, an archive between 1 byte and 8 MiB, a SHA-256 absent from the prior corpus, and no duplicate SHA-256 in this corpus. The first 40 eligible archives were selected. Forty-three candidates were screened; three were excluded for having at most three triggers. Runtime behavior and EUD usage did not affect selection. This is a reproducible random sample from four sampled search pages, not a statistically uniform sample of all unique site scenarios: filename aliases and the eligibility screen affect inclusion probabilities.

The manifest preserves page URLs, offsets, response hashes, captured ID/filename rows, shuffled IDs, screening decisions, map page URLs, archive URLs, byte lengths, archive SHA-256, and the site-reported CHK SHA-256. Mutable API pages need not remain identical; the pinned snapshot reproduces the actual draw.

## Extraction and feature inventory

`tests/scmscx_corpus92.py` verifies the draw and downloaded hashes, extracts the original archives without rewriting them, and produces `validation/ums-corpus-features92.json`. With the protected-header MPQ correction, all 40 CHKs extract and match the site-reported SHA-256; all 40 inventories parse. Inspector binary/script hashes and input preservation are recorded.

The actual CHKs contain 19,794 trigger records. Thirty-six maps have custom unit name entries, 20 use shared-vision-on actions, four use shared-vision-off actions, 34 display trigger text, and 20 have preserved display-text triggers. Seven place carriers. Twenty-two metadata records reference WAV paths. Presence is evidence that these features occur in the corpus; it does not establish successful execution of every trigger, successful decoding of every referenced sound, or completed gameplay.

Run after `scripts/prepare_native.py` has prepared the desired engine:

```sh
python3 tests/scmscx_corpus92.py --download
# If the cached extractor belongs to an older engine, pass a freshly compiled
# tests/native_mission_extract.cpp executable with --extractor PATH.
python3 tests/run_ums_corpus92.py --data /path/to/core-mpqs \
  --exe /path/to/native-integration --corpus-dir build-native/ums92-maps \
  --frames 6000 --timeout 90 --output validation/ums92-corpus.json
```

The build92 wrapper keeps map human slots occupied by idle peers, to avoid instant victories caused by closing all opponents. It runs every selected map; exact EUD-memory and inspected extended-player rejections are classified separately from runnable smoke passes. Other errors, including AI and terrain failures, remain `engine_gap`. The raw report is retained alongside the classified report. Source, executable and archive hashes are checked across execution. Actual frames, early outcomes and save-continuation checkpoints are reported individually; a requested ceiling is not an assertion that every map reached it.

## Baseline observations

The immutable build91 executable (SHA-256 `880aac78210c60c41701b21ec7875ef0cf9167323d726d0db94282fcd4ea0ddd`) ran all 40 maps with an 1,800-frame ceiling and 90-second per-map timeout. Thirty reached the requested bound or a game outcome; ten reported errors. This was a headless no-input smoke test, not a playthrough. The baseline occupied one human slot; final idle-peer results therefore are not a direct performance comparison. The baseline logs are retained under ignored `build-native/ums92-maps/baseline91-logs/`. Final combined build92 runtime results are recorded separately by the main integration run.

| Map | Baseline finding |
|---|---|
| G4Dqc2dr | Extended placed owner 132 unsupported |
| 3zsxYgH3 | Extended placed owner 199 unsupported |
| zhDrgBd7 | THG2 unit owner 12; also valid UNIT type 218 with owner 157 |
| HyhjDjrt | AI script error; tracing found unsupported `give_money`, then `creep` after the focused give_money fix |
| r3h3hgy5, xk9hpy5k, dDzjhH8B | EUD memory triggers unsupported |
| 97RxyDYs | Protected MPQ fake headers; corrected extraction now exactly matches site CHK |
| Y34x9qjc | All-FF, out-of-map THG2 sentinel rejected before the existing skip |
| tHVH7c48 | Terrain region limit: too many regions/nooks and crannies |

The protected MPQ map also contains EUD conditions, so corrected extraction alone does not make it supported. Raw owner-byte inventories include all-FF invalid-unit sentinels; `extendedPlacedOwnersForValidUnitType` distinguishes valid unit IDs from those sentinel records. Unsupported actual extended players and EUD triggers remain explicit failures.

## Final combined build92 run

The unchanged final native executable ran all 40 selected maps with every human slot occupied (idle peers), a 6,000-frame ceiling and a 90-second per-map timeout. `validation/ums92-corpus.json` and its adjacent raw report record every map, executable/source hashes, and unchanged original archives.

- 31 maps passed bounded simulation/render checks: 23 reached 6,000 frames; eight reached an earlier scenario outcome.
- 30 maps verified exact save continuation through the frame-240/frame-720 checkpoints.
- Four maps rejected unsupported EUD memory operations, and three rejected actual extended-player units. These seven are not runnable compatibility passes.
- Two maps remain engine gaps: SpecialForces Kerri World (`HyhjDjrt`) and MP2 (`7y6htx6D`) report an AI script error. The report deliberately remains `passed: false`; those failures are not relabelled expected errors.

WWI Trench Warfare now reaches 6,000 frames and verifies save continuation after the duplicate-terrain-section correction. The all-FF THG2 map (`Y34x9qjc`) also reaches 6,000 and verifies continuation with idle peers after the sentinel ordering correction. The protected MPQ map (`97RxyDYs`) now extracts correctly and reaches the explicit unsupported EUD admission check. MP2's error was exposed by the longer idle-peer run; its earlier 1,800-frame single-human result does not demonstrate that path works.

These are unattended native smoke tests. They do not establish completed gameplay, all player choices, every sound, or physical Android behavior.

## Selected maps

| # | Source | Archive bytes | CHK bytes |
|---:|---|---:|---:|
| 1 | [Team Micro Arena Overloaded.scx](https://scmscx.com/map/D6HT9Rs3) | 50,314 | 652,142 |
| 2 | [Pokemon Catchers___.scx](https://scmscx.com/map/c8Bhdkd7) | 100,549 | 800,404 |
| 3 | [starcraft_dream v2.0.scm](https://scmscx.com/map/GGrTb9RG) | 53,946 | 211,963 |
| 4 | [StarGate Atlantis Diplo v3.scx](https://scmscx.com/map/36TRzBs4) | 69,018 | 1,083,739 |
| 5 | [EUD릴레이케리건키우기5.9.scx](https://scmscx.com/map/G4Dqc2dr) | 1,412,772 | 10,866,969 |
| 6 | [Random Zone Control.scx](https://scmscx.com/map/3zsxYgH3) | 141,374 | 1,773,208 |
| 7 | [War in Greece V beta.scx](https://scmscx.com/map/V46RpsVs) | 868,827 | 1,113,210 |
| 8 | [New Guardians 4.0.scx](https://scmscx.com/map/zhDrgBd7) | 63,999 | 1,033,769 |
| 9 | [[ Micro Squares ].scx](https://scmscx.com/map/fc4GdB4h) | 20,663 | 62,138 |
| 10 | [8000000__ÀÇ __¹ö__ Àâ¾Æ_ó.scm](https://scmscx.com/map/6gz86g56) | 43,298 | 518,449 |
| 11 | [SpecialForces Kerri World 1.scx](https://scmscx.com/map/HyhjDjrt) | 192,505 | 1,067,608 |
| 12 | [몰래_pc방_가기_final.scm](https://scmscx.com/map/tBfVsfhT) | 41,938 | 216,358 |
| 13 | [World Total War SE.scx](https://scmscx.com/map/gdhxq26p) | 463,249 | 4,855,743 |
| 14 | [WW2 War in the East 2.15.scx](https://scmscx.com/map/r3h3hgy5) | 287,156 | 5,386,323 |
| 15 | [Thirteen Colonies 1776 v2.0.scx](https://scmscx.com/map/9Ry2T2dc) | 250,034 | 1,310,419 |
| 16 | [Overmind Def v CPU GOLD 2.scx](https://scmscx.com/map/ydGxTRs6) | 42,516 | 470,002 |
| 17 | [TeamMicroArena Legends v.5.scx](https://scmscx.com/map/4675x6sd) | 65,854 | 959,331 |
| 18 | [Marine Special Forces 8.4c2.scm](https://scmscx.com/map/Gz4hGq54) | 188,937 | 658,917 |
| 19 | [Terran defence 2.06.scm](https://scmscx.com/map/jyRRYRdc) | 114,432 | 1,061,663 |
| 20 | [Survival In Mars 3.5 EZer1.scx](https://scmscx.com/map/8Yst3hT6) | 119,261 | 1,326,395 |
| 21 | [랜덤으로손해본다.scx](https://scmscx.com/map/cY4j7bjr) | 86,425 | 637,671 |
| 22 | [[미궁]_이브이와_함께_춤을F.v.scx](https://scmscx.com/map/xk9hpy5k) | 3,730,415 | 4,886,016 |
| 23 | [The Keldren Wars V7.scx](https://scmscx.com/map/7fYDkpsD) | 614,019 | 1,941,930 |
| 24 | [Resident Evil Lost Hope.scx](https://scmscx.com/map/5GT372Yt) | 418,783 | 1,808,419 |
| 25 | [Galactic Defense.scm](https://scmscx.com/map/TxYVc2k5) | 65,240 | 400,473 |
| 26 | [Space Platform Of Crap.scm](https://scmscx.com/map/zb77r9ck) | 33,013 | 219,429 |
| 27 | [빵상아줌마를죽여라1.4.scx](https://scmscx.com/map/TGqj37Ys) | 241,932 | 894,182 |
| 28 | [WW-Modern PacificV2.2.scx](https://scmscx.com/map/GygT4DV6) | 342,502 | 6,767,375 |
| 29 | [Maze Defense_.scx](https://scmscx.com/map/bsxpGG8j) | 46,835 | 1,371,162 |
| 30 | [긔엽긔 라바 피해.scx](https://scmscx.com/map/dDzjhH8B) | 176,275 | 161,481 |
| 31 | [zown mozgatorugo.scx](https://scmscx.com/map/kVy8RH93) | 133,920 | 3,100,126 |
| 32 | [terran12v.scm](https://scmscx.com/map/zccfHTB6) | 90,253 | 239,069 |
| 33 | [Lockdown v3.scm](https://scmscx.com/map/jrDRYT85) | 28,092 | 216,927 |
| 34 | [나짓놀 - 2015년 .scx](https://scmscx.com/map/9xdVq2ft) | 267,943 | 2,672,719 |
| 35 | [[미궁]알수없는 그 사람 v1.4.scx](https://scmscx.com/map/97RxyDYs) | 1,563,825 | 372,004 |
| 36 | [미궁의방2.scx](https://scmscx.com/map/D6Hb8qpp) | 197,066 | 616,240 |
| 37 | [쌀국수뚝배기 오빌리언1.9v.scx](https://scmscx.com/map/Y34x9qjc) | 264,240 | 531,274 |
| 38 | [MP2.scx](https://scmscx.com/map/7y6htx6D) | 75,989 | 742,802 |
| 39 | [WWI_Trench_Warfare_v_4.6.scx](https://scmscx.com/map/tHVH7c48) | 211,915 | 7,721,223 |
| 40 | [m짱구는 못말려 블러드2.scx](https://scmscx.com/map/4G5sxjz9) | 58,244 | 255,983 |
