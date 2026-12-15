# Test111 — Poker cards and common UMS behavior

Poker's Banner is a Dark Archon whose Mind Control button was buried behind unrelated generated morph commands. A map-wide EUD requirement edit incorrectly made the fallback card advertise those commands. Test111 uses the proper fixed stock card in that case, while retaining authored custom button sets. The original Banner now exposes Mind Control on its first page. Separate original fixtures exercise real ownership transfer, omitted-input controls, saved continuation and exact replay; a real human-player ban inside Poker has not been demonstrated.

## Ordinary UMS additions

Capture the Flag already existed. This build corrects its placement/creation deadline from 600 frames to 600 elapsed game seconds, normally 9600 active simulation frames. Pauses do not consume the deadline. Existing saved flags are retained; start a fresh match to observe corrected initial behavior. UMS capture scoring and victory remain map-authored.

Eight mineral/gas cargo objects now share the worker pickup lifecycle. Common pickup search, eligibility, order cadence and invalid-terrain drops follow verified original behavior, with no invented automatic resource reward.

Stock AI gains exact ownership queries, minute-based branches, research-start waits, deferred thread termination and cleanup, and an explicit generic-destination patrol adaptation. Raw continued-game trigger flags, result precedence and blocked result actions now work. Ordinary solo UMS also gains blocking Center View with deterministic saved/replayed camera motion, and cinematic Escape/Android Back with authored locks and recorded input.

The largest remaining UMS gap is original AI region/attack/scouting parity. Detailed limits and evidence are in [UMS_AI111.md](UMS_AI111.md), [UMS_POWERUPS111.md](UMS_POWERUPS111.md), [UMS_TRIGGERFLOW111.md](UMS_TRIGGERFLOW111.md), [UMS_CINEMATIC111.md](UMS_CINEMATIC111.md) and [UMS_CENTER111.md](UMS_CENTER111.md).

## Compatibility choices

- **64-bit wireframes:** a different memory layout, not a quality upgrade. Classic EUD readers/writers can break when forced to use it. The tested Universe original needs the 64-bit profile and Modern timing.
- **Korean:** supports English ASCII, but cannot replace every legacy encoding. Western accented and Cyrillic bytes can decode differently. Valid UTF-8 is already recognized; the selected custom-map language is remembered.
- **Modern timing:** a different trigger-visible compatibility profile. It is not a universal speed or smoothness improvement. Keep the profile the map expects.

## Downloads and validation

The APK and source are test111. Use the same build on every multiplayer device. Save schema 20 retains migration from genuine test110/schema 19 saves; old replays and network builds have explicit version gates.

The separate community ZIP contains 32 unchanged original maps and no generated regression fixtures. Its README lists required settings, prior evidence and remaining limitations. Keys Movement, Bounce Ball, Team Micro and Random Hero Defense are excluded because of unresolved behavior. TrainingPVE is a real community scenario and remains included.

Current gates are enumerated in `tests/release_plan111.json`; final release and archive receipts establish exactly what passed. Historical validation is retained unchanged. Host-native saves/replays and Java tests do not imply completed map wins, physical Android testing or two-phone radio testing. The earlier 132-map testing pack is not replaced by this community-only download.
