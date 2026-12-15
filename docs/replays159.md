# Replay compatibility in build 159

This release adds **limited SC:R replay support**, not universal Remastered compatibility. The admitted SC:R profile is GCFG version 1, build **10145**, with the observed configuration flags 0 or 4. Other builds fail with an explicit compatibility error before the current game is replaced.

The restriction is intentional. Six real recordings were examined. Two build-10145 recordings provide useful command-reference evidence; other tested builds showed persistent missing or incorrectly owned selection references. Replaying the same file twice produces the same world even when that world differs from the original game, so repeatability alone was not used to admit a profile.

| Format | Handling |
| --- | --- |
| Classic `reRS` | Existing classic command and container support retained; Top vs Bottom initial alliances/vision added. |
| StarDroid build 159 | Integrity-checked settings footer; local AI, scenario metadata, and observer role retained. |
| SC:R `seRS`, GCFG 1/build 10145 | Supported with the restrictions below. |
| Other SC:R builds/configurations | Explicit rejection; no silent version substitution. |
| Older StarDroid engine revisions | Existing exact-engine requirement retained. Build 159's simulation changes require a new recording. |

## Admitted SC:R settings

Both exact LMTS tuples are recognized, in images/sprites/lone sprites/units/bullets/orders/fog sprites order:

- Classic: `5000, 2500, 500, 1700, 100, 2000, 500`.
- Expanded: `10000, 5000, 1000, 3400, 400, 4000, 1000`.

BFIX must be exactly `(4, 0)`. GCFG bytes other than the recording timestamp must match the admitted build/configuration profiles. Unknown metadata, duplicate sections, new limits, new configuration versions, unsupported commands, and malformed frame boundaries are rejected. SKIN and CCLR are validated as bounded cosmetic blocks; StarDroid continues using its selected graphics and existing palette rendering.

Containers use bounded raw/zlib segments with section CRC and zlib integrity checks. File, action and map limits remain 128 MiB, 16 MiB and 64 MiB respectively. Protected SC:R string tables use the engine's bounded invalid-offset placeholders, without changing classic replay admission.

The six widened commands preserve positions, order IDs, queued flags, selection operations, unload targets and all generation bits. The LMTS unit capacity selects the tag layout. There is no first-tag guess and no arbitrary nearby-unit fallback. Stable StarDroid unit indices are mapped to the recorded allocation order, including the first slot and the second 1,700-unit segment.

Replay-only rules apply the declared pools, the 80% Halo Rockets cap, the 90% order threshold, the BFIX order-allocation rule and its build-dependent SCV exception. Ordinary live matches retain their existing capacities and rules. External UMS force IDs remain 1–4 because StarDroid already uses that representation; an upstream subtract-one adjustment would be wrong here. Top vs Bottom allied victory and shared vision are installed before initial map processing.

External EUD recordings and computer-player melee recordings without StarDroid's AI setup remain unsupported. Unknown recordings are never converted by dropping commands or changing gameplay map sections.

## Observer recordings

The build-159 footer records the local observer role independently of combatant slots. Observer recordings contain computer combatants and no human combatant. Playback restores the role before creating checkpoints; changing or restoring the viewpoint keeps the observer view and fog owner consistent. A closed presentation fallback slot does not replace an active combatant's resource display.

## Verification

Run `python3 tests/run_replay159.py CORE_DIRECTORY FIXTURE_DIRECTORY`, then `python3 tests/audit_replay159.py` to assert the observed command-reference results. The fixture directory is the external `src/cli` folder from the reference repository below. The runner hashes all compiler dependencies, preprocesses an immutable translation unit, records the binary hash, and verifies that source and external inputs remain unchanged during execution. `validation/replay159.json` contains the resulting receipt and detailed output.

The final suite checks two admitted real recordings to the end, repeated full-world equality, checkpoint/backward-seek equality, modern/classic command equivalence for classic limits, malformed containers and metadata, full-width generations, order-allocation boundaries, and four explicitly rejected profiles. Selection diagnostics record the last frame a missing tag was alive, current slot generation/type/owner, completely unresolved selections, and wrong-owner members of **multi-unit** selections; single-unit enemy inspection is not treated as an inconsistency.

The independent observer suite additionally checks own observer recording/playback and seek parity. There is no independent retail frame-state oracle or physical Android fidelity result. Zero inconsistent commands is useful evidence, not a proof that every possible game in that profile reproduces retail exactly.

## Behavioral references

Implementation was adapted to StarDroid's existing code and data model; no external source file was copied wholesale.

- [Open1161HD reference checkout](https://github.com/nikoltu/open1161HD-android-native): commit `74b02295b8c0323a8ab6566801dda5caf64d4b94`.
- Real recording fixtures: [imbateam-gg/downgrade-replay](https://github.com/imbateam-gg/downgrade-replay), commit `356c283e9913dc329446a44386bc572d6ddf18f1`. Fixture files are not redistributed.
- Metadata/rule investigation: [marianogappa/openbw-go](https://github.com/marianogappa/openbw-go), commit `6886509d1c67e2ef8508eda4f8a065cf1ef5513e`, especially `downgrade/settings.go` and `docs/desync.md`.
