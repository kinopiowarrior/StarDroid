# Single-client local memory context

In a match with exactly one human in the original roster, local
keyboard, pointer, chat editor, camera, text memory, selection, buttonset,
console and command-buffer addresses belong to that client. Computer-owned
triggers inspect the same client memory. Trigger ownership and CurrentPlayer
remain independent; CurrentPlayer can still be an EPD during compiled code.

Test105 derives the client slot from the immutable initial `rep.players`
controllers. The result is cached transiently and invalidated after save/load,
including replay checkpoint restore. Current controllers, race changes,
departure, local presentation selection and replay viewpoint do not change the
identity. Zero or multiple original humans in a non-network context produce an
explicit compatibility error instead of selecting an arbitrary client.

The camera transaction begins and finishes for this client during each trigger
owner's pass. Raw camera and text writes therefore reach the same client as
reads. Native CenterView, DisplayText and recorded camera commands retain their
explicit recipient; they are not reassigned to the trigger's local-memory
context. Derived queued commands are stored under the client and execute through
the existing validated command adapter. Shared world memory is still canonical.

Network matches with multiple original humans retain the existing trigger-owner
projection, even if all but one later leave. A genuine one-human network match
has one local client while preserving network session flags and command cadence.
This change does not implement replicated local
VM state for multiplayer computer-owned input code. Such programs can have
independent per-client scratch, modified triggers and outgoing commands before
their authored synchronization; a keyboard alias would not model those states.

`tests/run_eud_client105.py` generates original CC0 fixtures and checks two
possible sole-human slots, computer-owned code with CurrentPlayer set to an EPD,
real framed input, all affected local-memory views, explicit camera recipients,
ambiguous-roster rejection, departure/viewpoint stability, restore invalidation,
preserved multiple-human network projection after departure, actual queued
movement in both solo and one-human network sessions, arbitrary-frame saves and
exact replay under a computer viewpoint and after seeking. Both timing profiles
are exercised. Original-map probes are separate bounded gameplay evidence, not
complete-playthrough claims. No save fields or save version are added.
