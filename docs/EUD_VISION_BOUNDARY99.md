# Sight range boundary investigated in test99

The original God Tower Defense 4 and 5 archives still stop at a native vision boundary. Their authored trigger programs set Zeratul's sight range to 12 and Sarah Kerrigan's to 13. Test99 preserves those raw DAT values. It does not silently clamp them or invent additional sight masks.

## Original-map diagnosis

Both archives reach frame 32 with the modern timing profile and provider rate 24. The first rejected vision update belongs to player slot 7's Zeratul at pixel position `(2516, 3249)`, with range 12 and visibility mask 192. Kerrigan at `(1998, 3244)` has range 13 in the same failure snapshot. Slot numbers here are zero based.

| Original archive | SHA256 | First rejected frame |
|---|---|---|
| `God Tower Defense.scx` | `bc410351725a8dee05b69effcccb023e2735a04bde0bb11b56179db8ece8a5b6` | 32 |
| `갓타워디펜스5V0.10.scx` | `dff74734db1debdfb55e4212b3b22c5f193ced495ae7cf1965908c7d0d15ea78` | 32 |

`validation/eud-vision-diagnosis99.json` records failure logs, unchanged map hashes, diagnostic binary hash and unit fields. The private diagnostic build only added error context and dump fields. It changed no simulation behavior, and the source snapshot was restored after compiling. These diagnoses are **not passed compatibility tests** or completed playthroughs.

## Verified 1.16.1 behavior

The supplied executable was inspected statically, never executed. `tests/inspect_vision_reference99.py` pins its SHA256 and verifies six instruction sequences plus every initial sight-table record:

- The normal branch of `UnitSightRange` at `0x004E5BFD` reads the unsigned byte at `0x00663238 + unit_type` and returns immediately. It does not clamp the result.
- `RevealSightArea` passes this result unchanged to `0x004806F0`.
- The first bound check there is for the player visibility mask in ECX. The sight range in EAX is used directly as a 28-byte index into `0x00513A18`.
- The initialization call explicitly requests 12 records. Their initial dimensions run from 3×3 to 25×25, for ranges 0 through 11.
- The bytes at the hypothetical index 12, `0x00513B68`, belong to a separate byte lookup used elsewhere. They are not a thirteenth sight record.

`validation/eud-vision-reference99.json` records the exact witnesses. This establishes the retail boundary, rather than a missing larger-radius table in the native implementation. It does not establish how a newer Remastered EUD adapter handles an invalid value.

## Modern adapter evidence and remaining work

Blizzard engineer Elias Bachaalany's [RECON 2018 presentation](https://recon.cx/2018/brussels/resources/slides/RECON-BRX-2018-Starcraft-Emulating-a-buffer-overflow-for-fun-and-profit.pdf), slides 90–91, documents bounded-array adapters. Their shadow values can retain incomplete or invalid DWORD writes while the real backing data retains its previous valid value. The example shown is the unit-flingy array, with an exclusive bound of 209; its packed DWORD is committed only when every byte is valid.

That is evidence for a general adapter design, **not evidence that sight range uses that adapter**. No primary sight-specific modern implementation or comparative execution was available for this investigation. Applying that policy to sight, clamping to 11, or constructing a radius-12 mask would each add an unverified gameplay rule. A modern reference for this exact field is needed before expanding this boundary.

```bash
python3 tests/inspect_vision_reference99.py --reference /path/to/StarCraft.exe \
  --output validation/eud-vision-reference99.json
```
