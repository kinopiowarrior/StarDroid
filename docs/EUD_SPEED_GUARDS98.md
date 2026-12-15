# Three startup failures traced to the speed ABI

God Tower Defense4 VZ001, God Tower Defense5 V0.10, and Personal Wall Defense VT5 still do **not** pass startup. Test98 identifies the branch that rejects the native session: all three require a timing representation different from the current native four-frame batch value. This supersedes the **unresolved literal-zero** classification in `EUD_STARTUP_GUARDS97.md`; that historical receipt remains unchanged.

No production timing behavior, map payload, null-memory handling, or Defeat behavior was changed for this diagnosis.

## Evidence from unchanged maps

A separate diagnostic build copied the then-current test98 sources and recorded actual values while evaluating conditions. All three original archive hashes match `tests/eud_maps97_sources.json`. Each original map:

1. Reads `0x0051CE84` and `0x0051CE88`; both values are **4** in this network-mode run.
2. Copies the values to its own compiled variables and compares against the same seven accepted pairs below. All seven first-value comparisons return false.
3. Runs its rejection-message loop and reaches an original `Memory(0, Exactly, 0)` condition. Evaluating that invalid read fails before returning any value. Its authored true branch leads to Defeat; the seven accepted paths skip this rejection and share a later continuation.

| Map | First comparison | Copied timing variables | Invalid-read trigger |
|---|---|---|---|
| God4 | `0x19B78E88` | `0x19385308`, `0x19385350` | `0x19D861D0` |
| God5 | `0x19B210E8` | `0x1962C648`, `0x1962C690` | `0x19AC8D4C` |
| Wall Defense | `0x193C84D8` | `0x19240904`, `0x1924094C` | `0x19421600` |

God5 and Wall Defense actually display the Korean warning that accelerated-speed play is prohibited. God4 invokes DisplayText for string 9, but that string already contains only the two formatting bytes `13 1E` in the original CHK. Its missing visible wording is not introduced by the port. The separate anti-UDP messages found in these files are **not** the branch selected by the recorded run.

The null-condition bytes are identical in original and live payloads. No writes were observed through the instrumented EUD write path to their condition fields. The trace's null-read row has `pass -1`: its zero-initialized diagnostic `value` field is **not** a successfully read zero. Returning fabricated zero would enter the authored Defeat branch; suppressing that branch would change the map.

## Why the accepted numbers differ

An independently authored, pinned primary implementation named [`SpeedBan`](https://github.com/Nyxilian/epScript/blob/b8255ac6e9079df431cae812b3d85ce8d8422871/VultureC%20Bullet/BulidData_VultureC/eudplibData/TriggerEditor/__epspy__/functions.py) reads the same addresses, tests precisely the same pairs, labels them by turn rate, and prints the same warning before Defeat. Its blob is `c9196b8bc53a95575359c8e0cce21b3d0f6aee6a`. This is evidence for the meaning of the pattern, not a claim that this repository contains the three maps' exact original source.

| Source turn-rate label | `0x51CE84` | `0x51CE88` |
|---:|---:|---:|
| 24 | 1000 | 1000 |
| 20 | 1042 | 1190 |
| 16 | 1302 | 1488 |
| 14 | 1488 | 1701 |
| 12 | 1736 | 1984 |
| 10 | 2083 | 2381 |
| 8 | 2604 | 2976 |

These consumer values match `max(1000, round(1,000,000 / (frame_ms × turn_rate)))`, using 48ms and 42ms respectively. That formula is a numerical inference from the pinned consumer signature; a modern StarCraft executable implementation was **not** inspected. The maintained [`euddraft` sound looper](https://github.com/armoha/euddraft/blob/50ed1bc2177777273b60f03f53971e450b0db82d/lib/soundlooper.py) also consumes large values at these addresses when compensating for altered speed. Therefore the mismatch concerns a shared consumer convention, not just a single map's arbitrary constant.

The caller-supplied **1.16.1** executable was inspected only as bytes. Its SHA256 is `ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46`. Its function at `0x004D92A0` uses a different unit: **integer frames per provider turn**. Relevant verified instructions are:

```text
004D9327  sub ecx, 4
004D932E  mov edi, [ecx + 005124F4]  ; corresponding frame interval in ms
004D9334  imul edi, esi             ; interval * provider turn rate
004D9337  xor edx, edx
004D9339  mov eax, 1000
004D933E  div edi                   ; unsigned integer division
004D9342  mov [ecx + 0051CE8C], eax
004D934A  mov [ecx + 0051CE8C], 1    ; solo or rounded-zero fallback
```

The loop covers all seven entries. The raw interval table at `0x005124D8` is `167, 111, 83, 67, 56, 48, 42`. The arithmetic is `max(1, floor(1000 / (frame_ms × provider_turn_rate)))` in multiplayer, and 1 in solo. It does **not** establish that this 1.16.1 table is scaled by 1000. For example, provider rate 20 produces 1/1 at the final two speeds; the independent consumer convention expects 1042/1190. The port currently exposes its actual native network batch length 4/4 instead. These are three distinct values with distinct meanings.

## Boundary and next implementation requirement

This is now a known timing-ABI mismatch, while compatibility remains failed. The next general solution needs an explicit, coherent version/timing/provider model, including the underlying scheduler, map speed changes, session initialization, save/restore, replay, and multiplayer agreement. Merely assigning 1000 globally would make these guards pass while misrepresenting the current transport and potentially breaking genuine 1.16.1 consumers. Selecting values by map name or matching the whitelist would also fail to provide an emulator contract.

This investigation adds diagnostics only. It does not claim the maps' later gameplay works or that a timing profile alone covers their remaining requirements.

## Reproduce

Use unchanged archives from the separate corpus and extracted `staredit/scenario.chk` files named `<archive>.chk`. The same retail assets used by native tests are needed for the diagnostic build. Neither script executes the uploaded Windows executable.

```bash
python tests/trace_eud_speed_guards98.py \
  --maps /path/to/maps --data /path/to/retail-data \
  --work /path/outside/project/fresh-guard-trace

python tests/inspect_eud_speed_guards98.py \
  --maps /path/to/maps --chks /path/to/extracted-chks \
  --traces /path/outside/project/fresh-guard-trace \
  --exe /path/to/StarCraft.exe --output /path/to/receipt.json
```

`trace_eud_speed_guards98.py` refuses an existing diagnostic source directory or a work directory inside the production project. It snapshots input hashes, builds an instrumented copy, captures the last 8192 trigger evaluations plus actual DisplayText calls, and records the resulting binary/log hashes. The inspector verifies every accepted branch, observed rejection, source value, original null bytes, and relevant retail instructions. Its success output deliberately says `analysisVerified: true` and `mapCompatibilityPassed: false`.

Recorded results are in `validation/eud-speed-guards98.json`; the compact trace excerpt and full source-input/build manifest are beside it. The diagnostic build has its own recorded source snapshot and is not a claim about the final packaged APK's complete test results.
