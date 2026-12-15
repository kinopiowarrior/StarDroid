# Mixed build-queue and energy readers

Eevee's original map reaches a whole-DWORD subtraction reader at frame 437. The accessed CUnit field at offset `0xA0` combines the final build-queue WORD with the unit's energy WORD. Test96 allowed energy writes but rejected arithmetic touching the queue half, even when the map restored it immediately.

Test97 keeps temporary queue-half arithmetic in the existing bounded read shadow. It leaves the native build queue intact. Once the low WORD is restored, any final high-WORD energy edit is committed through the typed energy adapter. Normal energy-only writes retain their existing behavior. A persistent queue edit still cannot finish a trigger pass or be saved, and a free-slot scan does not create a unit or expose stale memory.

The focused suite reconstructs complete DWORDs by subtracting their individual bits, covers zero and high energy values, the actual 128 subtraction, masked updates during a pending read, exact native queue preservation, save/hash restoration and free-slot boundaries. Its development run passed 45 checks. Original-map progression is recorded separately in the map regression report.

```sh
python3 tests/run_eud_energy97.py --data CORE --map EUD_MAP --out OUTPUT
```
