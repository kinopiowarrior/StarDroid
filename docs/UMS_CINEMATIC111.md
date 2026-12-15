# Ordinary cinematic Escape in test111

In an ordinary single-player scenario, Escape now skips an active cinematic begun by a trigger's **Pause Game** action. Android Back uses the same recorded input while skipping is available. Pending placement, target selection and command submenus consume Escape first. A menu pause, replay spectator or multiplayer game cannot emit the skip command.

The map keeps control: **Disable Debug Mode** (action58) locks that running trigger; **Enable Debug Mode** (59) unlocks it. Only currently running, unlocked triggers belonging to the local human acquire the temporary skip flag0x10. A successful skip clears that player's shared Wait slot and requests the next trigger pass. Other players' waits remain intact. A locked sibling keeps its lock and does not gain the skip flag, though the shared Wait slot is necessarily common to that owner. Future idle triggers run normally.

The existing skip-aware action dispatcher passes over cinematic waits, transmission and presentation actions, while gameplay actions such as Create Unit still execute. Completion releases a trigger-owned pause and clears temporary flags, including on a preserved trigger. Current/queued speech, captions and portrait presentation are cancelled in order; subsequent events from resumed gameplay may display new text. The Center View companion change cancels an active scroll from the same skip callback.

Command216 has no payload. It is recorded, replayed, excluded from APM, rejected by network command validation, and admitted only in a single-player human replay with a StarDroid extension footer. Existing trigger flags, Wait fields and outgoing commands carry the skip through saves; this change itself adds no save field. Native read-only query62 exposes availability for Android Back. The saved camera state added by the separate Center View change is documented with that change.

## Reference and regression evidence

`tests/inspect_ums_cinematic_reference111.py` checks twelve exact instruction spans against the caller-provided retail1.16.1 executable hash. It does not execute Windows code. The witnesses identify the actual Escape caller, Pause Game/single-player guard, running/lock/skip bits, per-owner shared Wait reset and presentation cleanup. The Campaign Index guard at WORD[0x57F244] is traced through mission loading and both campaign tables: base playable indices1–31 are eligible, built-in expansion indices32–64 are not. The existing catalog IDs preserve that distinction; ordinary UMS resets the index to zero. Primary descriptions are [SCM trigger actions](https://docs.scmjs.dev/triggers/actions/#disable-debug-mode) and [trigger flags](https://docs.scmjs.dev/triggers/the-trigger-record/).

The original CC0 native fixtures exercise the actual key handler, positive skip and omitted-input control, lock/unlock, a locked sibling sharing the owner's wait, another owner's independent wait, pending-cancel precedence, user pause, multiplayer, replay spectator and unpaused-wait controls. They compare every recorded/replayed frame hash and exact saved world continuation, including a save with command216 still queued and a save while the temporary skip flag is active. The Java harness compiles production `NativeCampaign` and checks cancellation of active/queued audio, captions and portraits, save/restore, persistent objectives and later ordered events. A second Java harness compiles the verbatim production `NativeSurface.back()` method and checks eligible, locked/unavailable, replay, target/build cancellation, modal/chat and pending-screen routes.

```sh
python3 tests/run_ums_cinematic111.py --data /path/to/game-archives --compile-lock /path/to/compile.lock
python3 tests/run_ums_cinematic111_java.py --java-home /path/to/jdk --json-jar /path/to/json.jar
python3 tests/inspect_ums_cinematic_reference111.py --exe /path/to/StarCraft.exe --output validation/ums-cinematic-reference111.json
```

Receipts are `validation/ums-cinematic111.json`, `validation/ums-cinematic111-java.json` and `validation/ums-cinematic-reference111.json`. The source-bound native runner rejects stale binaries and changed sources/inputs.

## Deliberate boundaries

This does not accelerate ordinary unpaused waits, multiplayer triggers or built-in Brood War campaign cinematics (retail disallows the latter). Compiled EUD trigger nodes own a different runtime list/flags contract, so EUD-VM cinematic skipping is left for later work instead of mutating unrelated classic trigger copies. The native and Java tests do not substitute for a physical Android test or a complete campaign playthrough.
