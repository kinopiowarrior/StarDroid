# Original-map coverage and remaining gaps — test100

The corpus contains 25 unchanged originals: five supplied maps and 20 community maps. Six community maps were added in this pass. The downloadable ZIP also includes 13 separate CC0 regression scenes. These maps are not bundled into the APK or source package.

The native matrix uses one source-guarded binary, Classic timing for all 25 originals, and Modern timing for eight explicitly selected originals. A passing profile requires real gameplay input, a saved continuation, exact replay parity for every checked frame, and matching simulation across the declared human viewpoints. Bounded initial play is not a completed winning playthrough or proof that every authored feature works.

The independent reviewer preserves every one of the 44 passing Classic mode checks from test99, the retained Modern Wall and Data Rescue modes, the original bytes of all 19 prior maps, and the exact bytes of the seven prior regression scenes. Failed maps remain in the download with their diagnostics.

## Added online originals

| Original | Source | Authored feature examined |
|---|---|---|
| EUD Keys Movement 003 | https://scmscx.com/map/rB64dT6R | W/D key input and mobile-grid movement |
| Futbol EUD 1.16.1 | https://scmscx.com/map/Hsrtb36z | Original 3v3 soccer controls and role setup |
| EUD Sniper Sanctuary II | https://scmscx.com/map/fVTxxdf2 | Native mixed-compression archive loading and dying-unit readers |
| EUD Single Dark Defense | https://scmscx.com/map/H2Gp9yz6 | Staged weapon bytes, signed collision dimensions and replay admission |
| EUD Bounce Ball II 0.8 | https://scmscx.com/map/yzq5jHGx | Packed session metadata and archive-handle reads |
| 336 Bound 1.01 | https://scmscx.com/map/ztB9HHDf | Local chat-open state reads |

Each archive was fetched directly from the site's original-file endpoint. The source catalog pins its URL, reported metadata, archive SHA256 and expected scenario SHA256. Native scenario extraction matched the reported bytes for all six originals. No archive, trigger or compiled payload was rewritten.

## Interpreting failed profiles

An unsupported memory access proves that execution reached a field the bounded compatibility layer does not provide. A failed generic movement assertion is different: it can mean that the harness selected a fixed menu unit instead of exercising a map's authored controls. In particular, Futbol's description calls for burrowing a Zergling; this pass has not demonstrated that action in a valid multiplayer role. Its failed profile is unverified control coverage, not proof that the soccer map is broken.

Keys Movement is a stronger behavioral result. The normal synchronized D and W key messages reached the original triggers. D moved the civilian right; W was observed by the map and consumed its debounce counter but did not move the civilian upward. The original W branch uses a nine-unit mobile grid. Placement or enumeration behavior remains a candidate cause; this pass does not claim that its precise cause was proved or repaired.

Zombie's tested P1-only solo session still loses at frame 123 because closing P8 activates the original P8 objective-loss trigger. Multiplayer movement, saved continuation, replay and viewpoints are checked separately. This is not a claim that every solo role is forbidden; alternate solo roles were not tested.

The corpus does not claim physical Android play, two-phone transport, arbitrary external plugins, general x86 execution, or complete EUD compatibility. The map ZIP README identifies each scene's authored behavior separately from harness-only checks.

## Evidence and reproduction

- [Pinned source catalog](../tests/eud_maps100_sources.json) records every original input and provenance.
- [Classic results](EUD_CORPUS_RESULTS100.md) and [Modern results](EUD_CORPUS_MODERN_RESULTS100.md) link to complete native logs and failures.
- `tests/run_eud_maps100.py --build-only` creates the binary and its source receipt; `tests/run_eud_corpus100.py` checks that receipt before running any map and verifies it again after the matrix.
- `tests/package_eud_maps100.py` regenerates each regression scene, checks its current native receipt, builds the ZIP, and imports the complete ZIP twice through the production Java importer.
- `tests/review_eud_corpus100.py` independently rereads logs, commands, inputs, hashes, prior passing modes, embedded receipts and map bytes before producing the final acceptance receipt.

The protected Single Dark replay case discovered during this corpus pass also received a focused host regression: a one-byte protected string-table placeholder follows the native loader's existing behavior, while ordinary truncated tables and malformed protected tables remain rejected.

## Specific remaining behavior

| Case | Observed limit | Scope of the conclusion |
|---|---|---|
| God Tower Defense 4/5 | Classic reaches the original speed-representation guard; Modern reaches sight radius 12, outside supported 0–11. | Still blocked; a different timing profile alone does not solve these two maps. |
| Personal Wall Defense | Classic reaches its original speed guard; the complete declared Modern profile passes. | Use the explicitly tested Modern setting. |
| Sniper Sanctuary II | `0x006124C8`, slot 1432 + `0xA0`, is the build-queue/energy word of an allocated dying Ghost. An authored subtract operation reaches this currently unsupported access. | Native archive loading and the earlier owner-reader fault advance. A read-only trace also finds a later persistent energy write; dying-unit field and lifecycle semantics remain incomplete. |
| Bounce Ball II | Reading the archive link at `0x30000000` remains unsupported. | Original triggers then move an archive from the list tail to its head through lasting link writes. Read-only projection alone is insufficient; exact retail lookup-priority effects need more evidence. |
| 336 Bound | Reading local chat UI mode at `0x0068C144` remains unsupported. | The original map gates Insert/Delete description hotkeys while typing. A recorded per-player chat open/close adapter is missing; constant zero would not reproduce that behavior. |
| Keys Movement | D moves right; the original W mobile-grid branch does not move upward. | Both key presses reach authored logic. The map does not pass the two-direction behavior check. |
| Futbol | A generic movement command does not move the harness-selected unit. | Authored burrow controls and a valid multiplayer role remain unverified; no broken-map claim is made from this result. |
| Korean Zombie Invasion | The tested P1-only solo session closes P8 and activates its original objective-loss trigger at frame 123. | Multiplayer components pass; alternate solo roles remain untested. |

The final Modern matrix covers eight originals: God Tower Defense 4/5, Wall Defense, Data Rescue, Sniper Sanctuary II, Single Dark Defense, Bounce Ball II, and 336 Bound. Three full Modern profiles passed (Wall, Data Rescue and Single Dark), including all retained Modern passes: nine mode runs, 12 viewpoint checks, and 16,800 exact replay frames. Raw failed modes remain visible in the report.

## Final totals

Classic passed 16 of 25 declared profiles: all five supplied maps and 11 community maps. Its 47 passing mode runs cover 82 viewpoint checks and 81,054 exact replay frames. All 44 previously passing Classic modes are preserved. Modern passed three of eight declared profiles, including the retained Wall and Data Rescue profiles.

Across the explicitly tested timing settings, 17 distinct originals passed at least one complete bounded profile. The combined matrices contain 56 passing mode runs, 94 viewpoint checks and 97,854 exact replay frames; these totals include separate timing-profile tests of the same map. Single Dark Defense is the newly passing original in this pass.
