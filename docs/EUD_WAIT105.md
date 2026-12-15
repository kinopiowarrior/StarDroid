# Authored frame intervals and Wait, test105

EUD changes to the canonical Fastest frame interval now affect trigger Wait timers. Previously, Wait always consumed42 milliseconds per simulation frame, even when the map changed the live speed table. Ordinary non-EUD scenarios retain42. The patch does not alter the separate projected frame×42 clock or introduce a shared speed-selection control.

## Primary instruction evidence

The caller-supplied retail1.16.1 executable is inspected as bytes only. Five spans are pinned in `tests/eud_wait105_reference.json` and verified by `tests/inspect_wait_reference105.py`.

- At `0x004D978A`, the caller reads the selected speed index from `0x006CDFD4`, loads its raw DWORD interval from `0x005124D8[index]`, and passes that interval to `RunTriggers`.
- At `0x0048A479`, `RunTriggers` forwards the interval to the timer updater at `0x00489CC0`.
- The updater preserves the `0xFFFFFFFF` Wait sentinel, compares remaining time with the interval unsigned, and either expires the Wait or subtracts that interval. Expiry requests the following trigger pass.
- The elapsed/countdown clock pause check follows Wait updates. An outer paused-trigger gate can skip the whole update, so the two pause paths must not be conflated.

No supplied Windows executable is executed or distributed. The static receipt is `validation/wait-retail-reference105.json`.

## Native behavior and limits

Native canonical simulation already runs at Fastest, slot6. The change reads that slot's live authored DWORD, rather than a constant42. Local UI pacing does not choose a different shared simulation speed. Raw0 is not clamped for Wait arithmetic; raw values above `INT_MAX` remain unsigned. The existing `-1` timer sentinel remains independent of the interval value. Expiry/pass ordering is unchanged.

Scenario Pause Game leaves trigger Wait processing active while freezing its scenario clock. The shared Pause input stops simulation frames and therefore freezes Wait as well. Focused tests cover both saved resume paths.

## Original-map impact

The unchanged God Tower4/5 programs set Fastest to25 milliseconds. Their intro Wait sequence,20-game-second countdown and8000-millisecond watchdog previously ran at inconsistent rates. The watchdog created a second defeat marker before the countdown could start the round. With live interval consumption, their ordinary start bonus, Create Probe queue input and subsequent rounds can proceed.

The corpus driver waits through the original intro, sends the ordinary train42 command at frame800, verifies the map consumes the native queue without refund and creates its actual Probe, then issues an ordinary movement command. Requested smoke duration is1,600 frames so the resulting saved checkpoint can continue for480 frames. Classic startup rejection and closed-slot solo behavior remain separate gates; this change does not bypass either map's checks.

## Reproduction

Run `tests/create_eud_wait105.py` to generate the two original CC0 fixtures, then `tests/run_eud_wait105.py --data CORE`. The focused suite covers all timing-profile arithmetic, unsigned extremes, zero, the permanent sentinel, nonselected slots, unchanged ordinary Wait, exact authored phase timing, actual movement, Classic/Modern solo/network saves,7,200 replay frames and both pause modes. Its native report identifies the actual engine build; prototype evidence must not be presented as a final integrated105 result.
