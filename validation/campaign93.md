# Campaign ambush regression — build 93

`patches/native-campaign93.patch` applies after `native-ums-ai93.patch` (and the capacity patch). It changes no persistent fields.

The report was reproduced using the caller's original StarCraft.mpq and BroodWar.mpq, with the same core archives restored for build 92. No original map or archive bytes are included in this source package.

The existing build-85 campaign test loaded the three missions but then removed their triggers/AI and substituted a Create+Order probe. Those checks passed on build 92 while the original ambush sequences remained broken. The new `tests/native_campaign93.cpp` keeps the actual triggers and AI for each campaign case and supplies controlled encounter entry: a stationary Marine, four existing player units moved into the tunnel, or a Nexus/Pylon plus an approaching original Zealot. These are focused objective checks, not full campaign playthroughs or Android visual QA.

The fixes address three distinct problems:

- A UNIT/UPRP initial burrow set logic flags but left the standing `Init` sprite. Initialization now finishes the original Burrow animation synchronously, removes its transition dust, and retains the final buried pose. It does not issue a playable Burrow order.
- Ordinary computer Zerg lacked the proximity behavior that wakes an ambush. Only Lurkers had a special AI handler. A stationary buried combat unit now emerges once for an eligible nearby visible enemy; human units, workers, and Lurkers retain their existing control paths.
- `Burrowed` is both uninterruptible and tagged with Burrowing technology ID 11. The strategic/Suic and SuiR dispatchers treated it as busy spellcasting and skipped it. They now queue the intended attack behind a single Unburrow, while active transitions still remain protected from repeated commands.

Unburrow also now clears only the sprite's buried bit instead of discarding all other sprite flags. The GPTP reference's `orders_Unburrow` uses the same targeted flag clearing; its `orders_Burrowed` also shows the computer AI callback missing from the underlying engine implementation. Reference: https://github.com/BoomerangAide/GPTP/blob/master/GPTP/hooks/orders/burrow_orders.cpp

Verified with the original trigger sequences:

| Mission | Controlled sequence | Result |
| --- | --- | --- |
| Into the Darkness (206) | Original first ambush | Three Hydralisks spawn buried, emerge exactly once, and damage the player |
| Into the Darkness (206) | Original second ambush | Eight Zerglings spawn buried, emerge exactly once, and damage the player |
| Escape from Aiur (301) | Original timed tunnel ambush | All 13 Zerglings spawn buried and emerge once when approached |
| Dunes of Shakuras (302) | Original base creation, proximity wake-up, ZCreated and preserved SuiR chain | All seven Hydralisks in the selected original spawn branch emerge once; ZCreated fires |
| Into the Darkness (206) | Preplaced buried Hydra | Pose remains stable; save/load plus 60 subsequent frames produces identical state |

The unpatched build-92 regression fails with `Burrow flags retained the standing Init image`. An earlier state-only probe additionally showed the actual ambush-created units remaining Burrowed indefinitely instead of attacking.

The nine-type animation matrix also passes for Drone (41), Zergling (37), Hydralisk (38), Defiler (46), Infested Terran (50), Lurker (103), Unclean One (52), Hunter Killer (53), and Devouring One (54). Each initial buried pose matches the completed pose from a real Burrow action. An instrumented engine audio callback observes zero sounds during initialization and the following 180 quiet frames, then observes ordinary Burrow/Unburrow sounds and the Lurker's internal iscript sound when commanded normally. Human-controlled units stay buried until ordered to emerge.

That matrix caught two Lurker-specific initial-state details: its Burrow iscript plays a sound internally and creates multiple dust images. The final patch uses a scoped, transient iscript sound mute and removes all matching transition-dust images. Random sound choice still executes its existing RNG calls; only audio emission is suppressed. The mute is restored before any ordinary gameplay action and adds no serialized state.

The initial focused comparison fixture was adjusted to make all map owners allied and the comparison units invincible: otherwise original map defenders could kill a test Drone, and an emerged Infested Terran could suicide into an enemy before the comparison/cleanup. The campaign ambush cases above retain the original alliances and actual combat, using durable stationary targets to observe damage.

The later high-capacity Lurker-map investigation also confirmed ordinary Lurker Burrow works: a burrowed Lurker intentionally returns to PlayerGuard for combat while its buried flag remains set. No change to that order-completion behavior is included.

Existing trap regression modes also pass: all six floor/wall trap types reveal once and damage an in-range target; all four fixed wall traps remain revealed for an out-of-arc threat, close when it leaves, and reopen/fire for a later front target. No additional trap change was justified by those checks.

Run the reproducible final regression after preparing the native engine, using externally supplied original archives. The data folder must contain `STARDAT.MPQ`, `BROODAT.MPQ`, `patch_rt.mpq`, `StarCraft.mpq`, and `BroodWar.mpq` (symlinks to caller-owned files work):

```sh
python tests/run_campaign93.py --data /path/to/core-and-original-campaign-archives
```

The runner always compiles the current native runtime and prepared engine, then executes every nine-type and original-mission case. It writes `validation/campaign93.json` with concise result lines, compiler/source/input/binary SHA-256 fingerprints, and source/input/binary stability checks. Historical unpatched-build evidence is embedded from `validation/campaign93-baseline.json`, so the source archive does not depend on retaining `.log` files. Existing report bytes are preserved under `validation/history/` using their SHA-256 in the filename before a later run replaces the current report. It does not rerun or modify earlier-build reports. Build output stays in `build-native/campaign93-final/`.

For a manual build without the provenance report:

```sh
gcc -O2 -c vendor/libsmacker/smacker.c -o build-native/smacker.o
g++ -std=c++17 -O0 -g1 -pthread \
  -DOPENBW_ENABLE_UI -DOPENBW_NO_SDL_IMAGE -DOPENBW_NO_SDL_MIXER \
  -Inative-engine -Inative-engine/ui -Inative-engine/web \
  tests/native_campaign93.cpp native/generated/wasm_backend.cpp \
  build-native/smacker.o -o build-native/native-campaign93
build-native/native-campaign93 /path/to/core-and-original-campaign-archives all
```
