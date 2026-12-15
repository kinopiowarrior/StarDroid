# Test110 — common EUD and terrain compatibility

This build continues from the exact delivered test109. The separate terrain
fix applies to ordinary UMS maps as well as EUD maps. Original maps are not
rewritten, and existing EUD options remain available above the thumbnail.

## Terrain and placement

Poker's card-changing controls are five Reavers. Test109 attempted to create
them at frame482, but newer Ice tiles fell back to impassable tile0 and all
five placements failed. Verified newer definitions mark those pads as fully
walkable high ground, while still prohibiting buildings.

The implementation derives terrain flags and collision from verified newer
CV5/VF4 definitions. Installation has no changes; the other seven tilesets
contain additional pieces. Artwork uses recipes made from the user's imported
classic pixels and is an approximation of newer artwork. The new terrain tables contain functional geometry and classic-art indices;
they do not contain tile pixels or game archives.

Static inspection found newer terrain in eight of the 36 original test maps:
Poker, Universe, Tank Defense Kai, Dance with Eevee, 336 Bound, Data Rescue,
Operation Blackout and Training. This establishes terrain coverage; it does
not claim that eight complete gameplay failures have been fixed.

Maps using the new definitions require a fresh match when an older save was
created with incompatible fallback geometry. Those saves contain cached
terrain and movement regions. Unaffected maps retain their existing asset
identity. The established six-piece Twilight compatibility path is preserved.

## Common EUD and UMS behavior

The EUD command buffer adds 28 standard gameplay packets, for 40 supported
packet shapes, only where
the engine supplies an actual consumer. Packet lengths and bounded IDs are
validated before dispatch. Normal ownership, technology and resource rules
still apply. The regular Cancel Nuke handler also checks ownership.

Three unit-status additions cover genuine disable, speed-upgrade and attack-
cooldown flags, using their real native consumers.
Raw speed flags do not invent an immediate speed refresh that the original
memory write did not perform.

Ordinary Bring conditions count a unit pending death while it remains present
in the location. Remove and completed death still remove it from the count.
The previous early exclusion blocked Vulture Control's first enemy wave.

## Validation and limits

The final checklist and current110 reports describe completed acceptance.
Historical109 reports remain historical. Saved continuations and exact-frame
replays are tested separately from startup. Host tests do not establish
physical phone input, radio behavior or completed winning playthroughs.

Use test110 on every multiplayer device. For the tested Universe original,
select **64-bit wireframes**. **Continue after EUD errors** remains optional and
off by default; skipped operations can still break map logic.

Windows machine code/DLLs, arbitrary native callbacks, unbounded client layouts
and arbitrary allocator edits remain unsupported. Keys Movement and Bounce
Ball remain skipped as requested.


## Remaining bounded API gaps

The audited `CUnit.cgive` helper still needs a validated ownership/list
transaction, and persistent per-unit `currentButtonSet` overrides still need
selection and lifecycle handling. Direct owner-byte transfers, Give Unit
triggers and bounded global button-table edits retain their existing support.

Queued Pause needs a provider-turn/replay ordering contract. Restart, Cheat,
LeaveGame and visible queued MinimapPing remain outside the new gameplay-packet
support. These limits are documented in [command support](EUD_COMMANDS110.md)
and [status/API support](EUD_FLAGS110.md); they are not counted as completed.

The control-group iterator correction returns iterators by value and fixes
indexed access. Optimized GCC and Clang tests run with AddressSanitizer and
UndefinedBehaviorSanitizer. It changes no saved state or memory layout.


## Current original-map acceptance

Poker passes all four timing/input-control contexts: five visible Reavers,
Scarab production and first-card replacement only with input, zero recovery,
save continuation and exact-frame replay. A rendered no-input capture shows
all five controls. The input capture shows the first control consumed after
its card exchange, as authored by the map.

Vulture creates its first 60-Zealot wave with its original chooser and driving.
UnderTower reaches Round 1 at frame 2370 and produces 156 actual P7 enemies by
frame 3000. The House produces its bed-investigation text after an ordinary
walk around the furniture and the authored training action. All six contexts
(two timing profiles per map) pass save continuation and exact replay, with
zero recovered operations, AI errors or graphics fallbacks. These are bounded
interactions, not completed winning playthroughs. UnderTower tower purchases
remain unverified.


## Delivery

The build passes 15 current validation reports, independent source
reconstruction, optimized iterator sanitizer checks, and signed Android
package checks. Both ARM64 and x86-64 are included, with 16 KiB alignment and the
same signing identity as test109. The separate map collection contains 132
maps: 36 unchanged community originals and 96 authored regression maps.

Use the APK to update the installed app. The source ZIP is a development
snapshot. Import the map ZIP separately; the community maps are not added to
the APK. All 121 retained map payloads stay byte-identical to test109.
