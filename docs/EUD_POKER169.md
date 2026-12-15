# Poker Defense 7.1.4: bounded compatibility, build 169

Build 168 did **not** make this map playable. It reached the initial hand only when its existing 64-bit EUD wireframe option was selected, then rejected a per-unit command-card change at frame 576. With the default EUD wireframe layout, it still stopped at frame 2. The earlier change did not execute Windows code or bypass errors.

Build 169 adds the missing per-unit command-card storage and native UI consumption, plus one verified unused CUnit byte that this map uses as scratch storage. It keeps strict errors for unsupported operations. This is further map compatibility, not a claim that arbitrary EUD programs work.

## Required settings

Start a **new** Custom Game with **Use Map Settings**. Under EUD options, use **Modern timing**, enable **64-bit wireframes**, and disable **Continue after EUD errors**.

The wireframe setting chooses the emulated EUD memory layout. It is independent of Classic or Remastered graphics. It is not changed automatically. If a map writes incompatible immutable wireframe headers with the classic layout, the error now explains how to start a new match with the 64-bit layout. Existing saves and older replays retain their recorded compatibility profile.

## Engine changes

- CUnit `+0x94` can hold an explicit per-unit button-set ID from0 through 249 on a live, completed unit. The engine retains its stock-card sentinel separately, so an authored override does not change the unit type or other units. The command-card renderer consumes the requested original BUTTONSET, even if the map did not edit that table. Its actions still go through existing bounded callback mappings and ordinary native commands.
- Adjacent cloak and movement bytes are protected. Unfinished, disabled and nuclear-targeting special cards remain native-owned. Creation, native type replacement, disable transitions and nuclear targeting reset the override. There is no permission to revive freed records or write arbitrary unit pointers.
- CUnit `+0x106` is an original unused byte. A live unit can store and read 0..255 there. Collision, pathing and healing bytes in the same DWORD must remain unchanged. The byte has no invented gameplay behavior.
- Schema 27 saves and replay engine 169 preserve the new capability and override. Legacy 168/161/160 continuations keep the old ABI. Network hashes include both new EUD values, including retained slot values where applicable. Unsupported IDs and malformed saves are rejected transactionally.

## Validation

The test uses the unchanged uploaded `[EUD]Poker Defense 7.1.4.scx`, 2,211,464 bytes, SHA-256 `9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f`. Neither that map nor retail game data is distributed in the source package.

```sh
python3 tests/run_poker169.py --data /path/to/retail-mpqs --map '/path/to/[EUD]Poker Defense 7.1.4.scx'
```

`validation/poker169.json` records the exact source and input hashes, executable receipt, strict recovery counter and separate results for field boundaries, wrong-layout guidance, actual-map acceptance, and the longer probe. Required acceptance checks include the initial five cards, rounds 1 and 2, an ordinary Move command from the map's authored command card, actual save continuation, and replay continuation across startup and that input. The longer unattended probe reports any next unsupported operation explicitly; such a failure is not called playable.

The final source-bound run passed:

- 1,816 field checks, including every valid button-set ID and every value of the unused byte, neighboring-byte protection, legacy gating, native card consumption and snapshot/hash checks.
- 4,800 actual-map frames: initial five cards, rounds 1 and 2, and an ordinary Move from the map-authored control card. Save restoration plus 180 continuation frames matched the recorded world; replay matched the first 800 frames across startup and that input.
- An unattended probe capped at 18,000 frames ended naturally at frame 12,685 with the map's round-4 loss and native defeat outcome. The formerly failing cleanup write completed. This was a real loss route, not a forced outcome or a winning full playthrough.
- All map runs used strict errors with zero recovered operations. The incompatible wireframe-profile test failed explicitly at frame 2 and displayed the new setup guidance, as intended.

This is host validation. Physical Android-device behavior, a winning full playthrough, every difficulty/quest/card combination and multiplayer Poker are not covered. No invalid-operation recovery, modified map bytes, forged trigger input, Windows DLL or x86 execution is used. Additional map paths may still require bounded adapters.

## Layout evidence

The original field layout is documented by `BoomerangAide/GPTP` at commit `ce321f0fa83174aee741b91f1b2eaec30300773e`:

- `GPTP/SCBW/structures/Cunitlayout.h`: `u16 currentButtonSet` at +0x94; cloak/movement at +0x96/+0x97; `u8 _unused_0x106` between pathing and healing fields.
- `GPTP/hooks/interface/buttonsets.cpp`: selected-unit `currentButtonSet` drives command-card selection.
- Native type/disable/nuclear lifecycle behavior is implemented explicitly; unverified native function addresses remain unsupported.

The portable engine already represented and serialized `unused_0x106`; it had no engine consumer. Build 169 adds the byte's bounded EUD write and deterministic hash coverage rather than inventing a callback or effect.
