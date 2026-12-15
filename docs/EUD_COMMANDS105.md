# Map-authored classic command queues — test105

EUD maps can now append supported classic game commands to the real 512-byte
buffer at `0x00654880`, publish its DWORD byte count at `0x00654AA0`, and read
the portable provider's actual capacity at `0x0057F0D8`. The byte count is not
truncated to a smaller integer. Masked writes preserve adjacent backing bytes.
Each executing trigger owner has its own canonical buffer, independent of the
local player, display selection, and network transport's outgoing queue.

The bounded command catalog is classic Select, Shift Select, Deselect, Control
Group, Default Order, Explicit Order, Stop, Hold Position and Resume. Packets go through
the existing native action decoder with classic generation-bearing unit IDs.
Normal native refusals, including stale IDs or unavailable orders, remain normal
refusals. A malformed packet, unsupported opcode, invalid enum, invalid owner,
or count beyond capacity fails before any owner's pending batch executes.

Dispatch follows external input and precedes scenario simulation: once per
single-player frame or every fourth network frame, using the existing provider
cadence. A batch published by triggers waits until the next eligible boundary.
Shared pause retains the batch until recorded external input resumes the world.
Map-authored Pause, provider keepalives, replay/client controls, and native
host extension opcodes are outside this initial catalog. Resume17 uses the
existing native Resume consumer; original Bounce Ball uses three such one-byte
commands before a Default Order to align its queue. A queued Resume does not
bypass shared pause: the batch still waits for external input to resume the
world, then executes through the normal decoder in the unpaused world. This avoids mixing
client transport state or recursively injecting provider actions into game state.

After dispatch, only the count clears. All backing bytes remain readable and
participate in the synchronization hash, including bytes beyond the current
count. Schema18 saves all eight buffers and counts; older saves initialize them
empty. Saves validate structural bounds, map mode and owner eligibility, while
packet validation occurs at dispatch. This preserves bounded intermediate append
states between provider boundaries. Player settlement clears pending counts.

Replay regenerates these derived commands from the original triggers. They are
not separately recorded or sent through `play_ui::outgoing`, which would execute
them twice. Live and replay paths use the same dispatch hook. Existing canonical
action selections and control groups also enter EUD synchronization hashes,
including stored group ID generations, because subsequent orders depend on them.

The primary reference is BWAPI's [classic offset declaration](https://github.com/bwapi/bwapi/blob/main/bwapi/BWAPI/Source/BW/Offsets.h),
checked against the supplied classic executable. `tests/inspect_eud_commands105.py`
verifies six pinned instruction witnesses for the outgoing count/buffer, exact
append length, retained backing bytes and provider capacity. The retained
`inspect_eud_pause104.py` adds six retail pause/Resume witnesses for the real
one-byte Resume command and its native state consumer. The retail code
caps the selected provider at512 bytes; 512 here is this implementation's actual
advertised capacity, not a claim that every retail provider advertises512.

The original Random Hero Defense map, SHA256
`c7dbde74e5e1f812a5357da9d254cbc67f745771571d83123cea2d3724f8a136`,
published the following15 bytes at frame65 under Modern timing after an ordered
right-button press at frame64:

```text
09 01 9d 05 15 40 00 50 00 00 00 e4 00 06 00
```

They select classic unitID `0x059D` and issue Move to `(64,80)` with no target
unit. The unchanged map reaches1,200 frames with the command consumer enabled;
that bounded probe is not a full playthrough. This is an input synchronization
proxy: at frame69 the map reads its native move-target DWORD as0x00500040,
subtracts baseline0x00400040, decodes the remaining bit20, and restores the
baseline. Physical displacement of that proxy is not the intended effect. The
separate original-map companion must establish the authored decoded state and
its input counterfactual, saved continuation and replay. Classic timing retains
its existing authored zero-address guard.

`tests/run_eud_commands105.py` builds original CC0 fixtures and exercises native
command effects, all-owner prevalidation, full capacity, masked storage, retained
bytes, canonical selection/group checksums, pending saves at arbitrary frame and
turn boundaries, both timing profiles, both viewers, single-player and network
cadence, and shared pause with same-frame external selection and resume, both
with and without actual Resume17 bytes inside the authored pending batch. No game
executable, game archive or edited community map is distributed.
