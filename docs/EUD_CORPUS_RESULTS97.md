# Original EUD map results — test97

15 of 19 unchanged original map files passed their declared bounded gameplay profiles. 4 remain blocked at startup; the complete corpus report deliberately has `passed: false`. These are initial gameplay checks, not completed winning playthroughs.

The corpus contains 5 existing caller uploads and 14 internet originals: 5 recovered earlier originals plus 9 additional files across 8 new families. All 19 were diagnosed. Passing gameplay profiles include 5 caller maps and 10 internet maps.

Across 42 passing profiles, the runner checked 77,454 exact replay frames and 71 authored human viewpoints. Each smoke/solo pass verifies ordinary unit movement or Potato's authored EASY selection and enemy waves, followed by native save continuation and every-frame replay hashes.

| Original map | Result | Verified profile |
|---|---|---|
| God Tower Defense4 | Blocked | unmapped canonical host-name data |
| Tank Defense Kai SE EUD 5.2 | Bounded profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| Turret Defense 1.9 | Bounded profile passed | MP 1200 frames, solo 1200 frames, 7 viewpoints × 1200 frames |
| God Tower Defense5 V0.10 | Blocked | unresolved literal null-memory guard |
| EUD Relay Kerrigan 5.9 | Bounded profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| WW2 War in the East 2.15 | Bounded profile passed | MP 1200 frames, solo 1200 frames, 7 viewpoints × 1200 frames |
| Dance with Eevee | Bounded profile passed | MP 1200 frames, solo 1200 frames, 6 viewpoints × 1200 frames |
| Cute Larva Dodge | Bounded profile passed | MP 1200 frames; solo excluded because closing the controller slot changes the challenge, 8 viewpoints × 1200 frames |
| Unknown Person Maze 1.4 | Bounded profile passed | MP 1200 frames; solo excluded because closing the controller slot changes the challenge, 6 viewpoints × 1200 frames |
| Zerg Special Force Unlimited | Bounded profile passed | MP 1200 frames, solo 1200 frames, 5 viewpoints × 1200 frames |
| Personal Wall Defense VT5 | Blocked | unresolved literal null-memory guard |
| EUD Survive 1.2 | Bounded profile passed | MP 1200 frames; solo rejected by its authored guard at frame32 (no gameplay credit), 5 viewpoints × 1200 frames |
| HeroCraft 2.0 | Bounded profile passed | MP 1200 frames, solo 1200 frames, 4 viewpoints × 1200 frames |
| Korean Zombie Invasion 2.2 | Blocked | overlapping authored stock command cards |
| Potatos Defense EUD | Bounded profile passed | MP 6000 frames, solo 3054 frames (authored defeat), 3 viewpoints × 1200 frames |
| Data Rescue | Bounded profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Operation Blackout | Bounded profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Training | Bounded profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |
| Wild Jungler | Bounded profile passed | MP 6000 frames, solo 6000 frames, 3 viewpoints × 1200 frames |

The null-memory guards in both God Tower 5 and Wall Defense are present in the original compiled STR payload; their purpose remains unresolved. Address zero is not fabricated. God Tower 4 needs a real shared host identity. Zombie now loads its protected MPQ and extended-owner resource correctly, but an authored overlapping command-card array remains rejected. See [startup guard diagnosis](EUD_STARTUP_GUARDS97.md).

Larva and Maze preserve their map-authored human controller slot and exercise the actual civilian role. Their solo mode is not included in the passing compatibility claim. Survive explicitly prohibits single play: its original trigger448 displays that restriction and defeats a lone human at frame32. That attempted solo run is retained but earns no gameplay credit. Other human peers remain idle. Physical Android play and two-phone transport are outside these native tests.

Evidence: [complete 19-input corpus](../validation/eud-corpus97.json), [successful gameplay subset](../validation/eud-maps97.json), [source manifest](../tests/eud_maps97_sources.json), and the hash-verified raw reports/logs in `validation/eud-corpus97/`. No downloaded map is bundled in the APK or source.

Frozen native test binary SHA256: `5eafaef82e6a2a87bea72135abe1bc73ef1f29226390bce6b7f6d074ddebd151`.
