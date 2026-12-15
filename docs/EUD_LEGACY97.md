# Classic legacy-location storage

Test97 permits the bounded 1,280-byte legacy location arena at `0x0058D740` in both original StarCraft and expansion games. It remains independent scratch storage; it does not alias the active 255-entry location table at `0x0058DC60`.

This distinction was checked against the caller-provided 1.16.1 executable (SHA256 `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`). The classic 64-entry MRGN loader at `0x004CB2F0` and the 255-entry loader at `0x004CB2A0` both copy into the active table. The reference to the old arena at `0x004CF744` belongs to conversion of old save data. The executable was inspected statically, never executed.

```sh
python3 tests/inspect_legacy97_reference.py --help
python3 tests/run_eud_legacy97.py --data CORE --out OUTPUT
```

The CC0 synthetic fixtures exercise a classic SCM with 64 locations under both classic and expansion rules, plus a Brood War SCX with 255 locations. Checks cover every scratch DWORD, masked writes, bounds, independence from live locations, actual trigger-created units, canonical hashes, a save at frame 240 followed by 480 continuation frames, and exact 720-frame replay. The development run passed 6,945 checks; the final receipt identifies the exact tested sources and inputs.

The arena retains its existing fixed size and exact bytes in schema10 saves. Other unmapped addresses remain unsupported.
