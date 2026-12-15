# Map-authored game speed

The seven 1.16.1 frame-interval DWORDs at `0x005124D8` now retain raw EUD arithmetic and feed the Android scheduler. Their stock values are 167, 111, 83, 67, 56, 48 and 42 milliseconds. Chinese Turret Defense writes 21 to the fastest entry at `0x005124F0`.

Solo games choose the table entry corresponding to the selected game speed. The additional 2x–16x controls scale the fastest entry. Replay playback scales the authored fastest interval by its playback multiplier, retaining the existing replay base-speed convention. Multiplayer uses the shared lobby speed index. A frame is charged at the interval that admitted it; writes performed by that frame affect the next scheduling decision. Restoring the original table value restores the ordinary speed setting.

Raw values remain exact in reads, hashes and schema10 snapshots. At the wall-clock boundary only, zero is treated as one millisecond and values beyond the positive Java integer range saturate at that range. Solo/replay work remains bounded to 32 steps per draw and multiplayer to eight. These are scheduling bounds, not extra simulation frames. Pauses, save barriers and replay seeking retain their existing behavior. Trigger text deadlines continue using the deterministic 42-millisecond logical frame clock.

`GamePacing97` runs EUD steps separately from rendering so a mid-draw trigger change is observed immediately. The camera is advanced before solo stepping, preserving the ordering of camera input followed by scripted CenterView. Rendering still occurs once per draw.

```sh
python3 tests/run_ums_network97.py
```

`EudPacing97Test` exercises faster/slower transitions, replay and extra-fast multipliers, all seven unmodified speeds, bounded extremes, three-device lockstep, pause, save and exact continuation. It runs alongside the retained two-to-eight-device, encrypted socket, map transfer, cache/save, transport and pacing tests. Native table tests separately verify actual EUD reads/writes and persistence. Host socket tests do not represent physical-phone radio testing.
