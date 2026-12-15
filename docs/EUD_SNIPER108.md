# Sniper Sanctuary: combat cause and bounded controls

The historical solo Defeat is ordinary combat after the old test's leftward
Move command. It is not evidence of a missing EUD memory field. No native
engine rule or original map is changed by this work.

The unchanged archive is `fVTxxdf2-EUD Sniper Sanctuary II.scx`, SHA-256
`30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f`.
Its extracted scenario SHA-256 is
`2dd48950c4922e286d8b512211eaa84fe082554cf60e3c8b9071744ab7ba7658`.

## Exact historical failure

Player1 starts with one Ghost at `(952,6051)` and 11 hit points. At frame120,
the retained test sends an ordinary selection and Move to `(888,6051)`.
The move enters fire from Player7's Sarah Kerrigan at `(602,5753)`.

| Native frame | Observation |
| --- | --- |
| 152 | A projectile from Sarah hits the Ghost using the map-selected weapon slot 56 (named Parasite in the original DAT enum). Actual HP damage is seven; HP falls from 11 to four. |
| 174 | A second bullet applies seven damage. HP becomes zero and the normal damage path calls `kill_unit`. |
| 174 | Original zero-based TRIG242, action1, executes Defeat for Player1 after Force1 has exactly zero Ghosts. Action0 contains the authored Mission fail message. |

At both hits, the live projectile slot has base damage 7, bonus 0, upgrade
level 0, damage type 4 (ignore armor), normal damage hit mode and size factor
256/256. The Ghost has armor 0 and no shields, defensive matrix, acid spores or
hallucination multiplier. Thus `(7 + 0 × 0) × 256/256 = 7` HP is the actual
combat result. The projectile slot records range 512 and cooldown 1; Sarah's
own ground-weapon slot remains 3. The test observes the actual projectile
instead of substituting Sarah's ground-weapon DAT entry. Original UNIx gives
the Ghost 11 HP and armor 0; its weapon-56 base damage is 0, so the live damage
is a runtime map change. Original Player7-owned TRIG235 supplies that change:
action25 writes 7 to `0x656F20` (weapon56 base damage), action21 writes a low
byte of 1 to `0x656730` (normal hit mode), action28 writes 4 to `0x657290`
(ignore armor), and action32 writes 512 to `0x657550` (maximum range). These
are unmodified authored SetDeaths/SetTo memory actions, independently tying
the observed projectile fields to the original map.

Both Classic and Modern reproduce this chain. Omitting the frame120 movement
keeps the same Ghost at its original position and 11 HP for 700 frames, with no
recorded damage or terminal event. The original left-move loss is retained as
an expected causal test, not suppressed or relabeled as a game-engine failure.

`tests/instrument_sniper108.py` adds observations only to a private snapshot.
The trace records projectile weapon, victim/source identities, HP, actual
damage, kill event, live EUD trigger node and action index. It also captures the
current weapon base/bonus damage and upgrade level, target armor and upgrade,
damage type/size factor, shields, defensive matrix, hit mode, range and cooldown.
The test recomputes the seven HP damage from those live values; it does not
assume the original weapon stats for Sarah or Parasite. The test maps that
node to the original raw TRIG242 record and checks its live Force1 condition.
Saved continuation from frame144 and exact replay must reproduce the entire
causal chain and final world. The serialized player defeat state must match;
replay deliberately keeps its viewer UI outcome clear so playback can continue.

## Separate production-source route

The normal binary uses untouched production source, without observation hooks.
It sends ordinary up/return/up Move commands at frames120,640,1120 between
`(952,6051)` and `(952,5987)`. The Ghost must reach each endpoint, retain 11 HP,
and keep the original EUD program running through 1,800 frames.

The route runs in Classic/Modern and solo/six-human multiplayer configurations.
Each case checks saved continuation from frame240 through720 and every frame
of an exact 1,800-frame replay, including the full serialized final world.
The multiplayer computers and all authored human slots are preserved; peers
other than Player1 remain idle. This is a bounded control route, not a completed
winning playthrough or a claim about every possible tactical action.

## Reproduction and scope

From the project root with caller-owned assets:

```sh
python3 tests/run_sniper108.py \
  --data /path/to/1161-mpqs \
  --map '/path/to/fVTxxdf2-EUD Sniper Sanctuary II.scx' \
  --compile-lock /path/to/compile108.lock
```

The runner emits separate receipts:

- `validation/eud-sniper108.json`: production-source safe controls, save and replay.
- `validation/sniper-diagnostic108.json`: observation-only expected combat loss;
  it keeps `diagnosticOnly:true` and `mapCompatibilityPassed:false`.

Both receipts bind all compiled source files, exact original map/assets and
binary paths. The diagnostic separately binds its instrumented snapshot and
records the instrumentation command. No original-client parity, full map win,
physical Android test or multi-phone radio test is established by these checks.

The test105 failed solo receipt and test107 static audit remain unchanged as
historical evidence. This test supplies the previously missing cause of the
Ghost's disappearance and a separate ordinary route that can reach save and
replay acceptance.
