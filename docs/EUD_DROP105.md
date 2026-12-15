# EUD drop countdowns and continuing multiplayer

Test105 connects the exact DWORDs at `0x0059CC78` (last closed drop window)
and `0x0059CC80` (remaining countdown) to the real multiplayer room. Reads and
masked writes retain all 32 bits. These are not spare storage fields.

After three seconds blocked on missing ordered input, the host's EUD match
opens a countdown. It follows the retail unsigned DWORD rule: reset to 45 when
the current clock exceeds last-close plus 120000; otherwise subtract two,
floor at zero and cap at 45. At simulation clock zero the initialized timestamp
lands exactly on the strict comparison boundary, yielding 43; a positive game
clock yields 45 for a first window. This projected-clock edge is tested. Wall time decreases the visible countdown while
simulation is stopped. At zero the host can select **Drop waiting players**.
Only peers currently missing input are removed. Their native command uses
leave reason 6, the engine's existing dropped-player path. Other players keep
playing. A peer that resumes sending input before removal remains in the game.

The timestamp and remaining countdown when the window closes are recorded as
an ordered provider command at a future turn. Every surviving device and the
replay receives the same values. The timestamp uses the existing portable
42-ms simulation-clock projection; device uptime is never injected into shared
memory. A pending closing record also supplies the host's next window budget
before that record can execute. Save barriers wait until accepted records and
departures have been applied. Background suspension does not offer a drop.

This uses the existing host-relayed room model. It does not add host migration
or reproduce every original SNet provider voting mechanism. The portable UI
is a waiting message and a host button, not an emulation of arbitrary dialogs.

## Correction to the test104 investigation

`EUD_SNIPER104.md` inspected the older two-player `NearbyMatch` path when it
concluded the provider could not continue after a departure. The actual
`NativeSurface` multiplayer entry point uses `RoomMatch`, which already
supports a departure boundary and survivor continuation. Test105 reuses that
path and adds the missing authored countdown, UI action, ordered clock record,
drop reason, and validation. No duplicate network engine was introduced.

## Evidence

Pinned eud-book references identify the two fields:

- [LastTimeforDropWindow](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/LastTimeforDropWindow.md)
- [DropTimer](https://github.com/armoha/eud-book/blob/fb21c468f412ec41a61ec0b5b920516efae7eaaa/src/offsets/DropTimer.md)

The supplied 1.16.1 executable independently establishes the opening rule at
`0x004A3320`, one-second countdown at `0x004A2F80`, closing timestamp at
`0x004A34AC`, and drop reason 6 at `0x004A3105`. The prior static inspector
retains the exact original Sniper trigger writes. No executable is redistributed.

Current validation is recorded in `validation/eud-drop105.json`: native memory
dispatch, malformed packets, authored triggers, real player removal, survivor
continuation, save and exact replay; production Java room tests with delayed
packets, recovery, a pending save, repeated windows, and ordinary room checks.
Java transport tests use a deterministic engine double; native behavior is
tested separately using caller-owned game data. Physical radio/device behavior
and complete Sniper playthroughs need separate verification.
