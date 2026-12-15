# Sniper Sanctuary: identified drop-window dependency

Sniper Sanctuary II still stops on its authored write at `0x0059CC78` in test104.
This is a network drop-window timer, not a missing CUnit field. No anonymous
storage, map-specific exception, or solo-only allowance was added.

The unchanged original map has SHA256
`30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f`.
Original TRIG record 238 contains these first two actions; the test103 live
trigger dump at frame 10, node `0x104584A0`, contains the same bytes:

| Address | Authored operation | Identified field |
|---|---|---|
| `0x0059CC78` | SetTo `0xFFF00000` | Last time the drop window closed, in GetTickCount milliseconds |
| `0x0059CC80` | SetTo `2` | Remaining drop countdown |

Pinned primary documentation identifies [the last-drop timestamp](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/LastTimeforDropWindow.md)
and [the countdown](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/DropTimer.md).
Static inspection of the supplied 1.16.1 executable confirms the consumers:
`0x004A2B20` and `0x004A3320` compare the current unsigned tick value against
`last + 120000` (DWORD arithmetic). An old timestamp resets the countdown to
45; otherwise the countdown is reduced by two and floored at zero. The second
routine opens the drop dialog and stores that count. Closing the drop loop
refreshes the timestamp at `0x004A34AC`. Initialization sets it to current
GetTickCount minus 120000 at `0x004720FE` and `0x004A2C19`.

Thus the authored pair is consistent with removing the wait before a player can
be dropped: for tick values below `0xFFF1D4C0`, it takes the subtraction path
and converts the value 2 to zero. This interpretation is bounded by the exact
unsigned comparison; it is not a claim about every possible uptime/wraparound.

The portable client already projects some timer memory onto a deterministic
42 ms game clock. That clock alone cannot implement this dependency. NearbyMatch
waits for ordered input, reports a wait, fails an unresponsive connection after
its provider timeout, and stops a lost match. It has no retail drop dialog or
operation that removes one lagging participant and continues the remaining
lockstep match. Storing these two values without a matching consumer would hide
the fault while discarding their authored effect. Replacing player removal with
match termination would also change the behavior.

`tests/inspect_eud_sniper104.py` checks eight exact PE instruction witnesses,
the GetTickCount import, both actions in the original CHK, and optionally the
observed live trigger bytes. It parses the executable as data and never runs it.
`validation/eud-sniper104-reference.json` records the result. This is an
identified unsupported dependency, not a map compatibility pass.

```sh
python3 tests/inspect_eud_sniper104.py --exe STARCRAFT_EXE \
  --chk ORIGINAL_SNIPER_CHK --live-triggers TEST103_MAP21_TRIGGERS \
  --output validation/eud-sniper104-reference.json
```
