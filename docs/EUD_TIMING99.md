# Explicit EUD timing versions

Test99 adds an explicit **Classic 1.16.1 / Modern EUD** choice for Use Map Settings sessions. The host chooses it in multiplayer; single-player custom games have the same choice. New games default to Classic. The setting is fixed before the first trigger, synchronized with the lobby, saved, hashed, and recorded in replays. It is never selected by map name, source hash, trigger signature, or a startup whitelist.

The two versions use different units at the same seven virtual addresses, `0x0051CE70` through `0x0051CE88`. Changing every map to one constant would break that distinction.

| Timing version | Network session table | Solo session table |
|---|---|---|
| Legacy test98, retained only for migration/internal callers | Four-frame packet length | 1 |
| Classic 1.16.1 | `max(1, floor(1000 / (interval_ms × provider_rate)))` | 1 |
| Modern EUD | `max(1000, round(1000000 / (interval_ms × provider_rate)))` | Same defined modern timing view |

New user-facing sessions use a fixed nominal provider rate of 24. The native contract supports integer rates from 1 through 24 for validation and future provider configurations; there is no separate user rate control. Legacy profile 0 must retain rate 24. Zero raw intervals use the same one-millisecond consumption boundary as native frame pacing; large raw DWORD values use 64-bit arithmetic without altering the stored bytes. Modern rounding is nearest, with ties upward.

The zero/overflow handling is a bounded port behavior. It does not reproduce a Windows divide exception or a wrapped 32-bit intermediate caused by deliberately malformed interval tables.

## What is proved and what is modeled

The supplied 1.16.1 executable was inspected statically. Its original arithmetic uses integer division with a numerator of 1000, not milli-frame units. The exact instructions and raw interval table are preserved in [the test98 investigation](EUD_SPEED_GUARDS98.md).

The modern equation reproduces every pair published by the pinned primary `SpeedBan` implementation: TR24 1000/1000, TR20 1042/1190, TR16 1302/1488, TR14 1488/1701, TR12 1736/1984, TR10 2083/2381, and TR8 2604/2976. These pairs refer to the 48 ms and 42 ms speeds. Independent `euddraft` audio timing also consumes scaled values. The modern producer executable, tie rounding, unusual mutated intervals, and its solo initialization were not independently reverse engineered; those details are explicit behavior of this compatibility profile, not claims of exact retail parity.

Blizzard engineer Grant Davies describes classic LAN's nominal TR24 and the Remastered maximum of 24 in [Turn Rates, Matchmaking, and You](https://us.forums.blizzard.com/en/starcraft/t/turn-rates-matchmaking-and-you/519). Primary consumer references are pinned in the test98 investigation.

## Frame pacing and transport

This is a versioned timing **view**, not a Storm network emulator. Native simulation still advances one deterministic frame at a time. Input transport still aggregates four frames per packet, applying that packet's ordered input before its first frame. The virtual provider rate is session metadata for the selected EUD ABI; it is not a measurement of Bluetooth/Wi-Fi packet frequency or device rendering speed. Changing profiles does not alter that transport ordering.

The seven map-authored frame intervals remain the actual pacing source consumed by `GamePacing97` in solo/replay and `RoomMatch.frameMs()` in multiplayer. Changes to those intervals also change the selected timing view. The compatibility layer therefore does not hide authored speed changes behind hard-coded accepted values. The existing deterministic negative timer remains `-frame × 42 ms`; real Windows uptime and pause-time passage are outside this change.

## Save, replay, and migration

Schema 12 records `timing_profile99` and `provider_rate99` in the canonical EUD state. Schemas through 11 restore legacy profile 0 / rate 24 rather than silently changing an existing match's visible values. Invalid profiles or rates reject the isolated candidate before replacing the live world.

The test99 replay footer records both fields before the bounded archive metadata. Replays keep the existing exact-engine-version rule: test98 recordings are rejected before replacing the current game, because corrected animation and other native effects can change their outcomes. A test99 recording may still contain legacy profile 0. Original imported map files and their startup rejection checks are unchanged. Selecting Modern resolves only the timing interpretation; later unsupported operations remain normal compatibility failures.

## Verification

`tests/run_eud_timing99.py` builds an original CC0 trigger fixture that changes the fastest interval from 42 to 21, then 7, then 42 while a unit follows a normal movement order. Both versions run in solo and multiplayer. Tests compare the actual native pacing getter, direct timing views, saved continuation, and every replay frame from three viewpoints. Separate checks cover the published modern pairs, classic TR8/TR12/TR24 integer results, masked destructive readers, admission bounds, initialization, and canonical hashing.

Genuine test98 save migration and explicit old-replay rejection are exercised independently by the save99 suite using the frozen test98 exporter. Original community-map compatibility is reported separately in the test99 corpus; passing this focused fixture is not a complete map-playthrough claim.
