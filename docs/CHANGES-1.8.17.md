# StarDroid 1.8.17 / build 159

This update starts from the delivered 1.8.16 source. Existing patches are kept
byte-for-byte; new engine changes are appended as separate patches.

## Local Observer

Choose Observer in a local custom game's setup. It is available for non-UMS
Melee, Free for All and team games with at least two opposing computers.
Observer does not consume a combat slot: two-start maps can run two computers,
and eight-start maps can run eight. All three races and existing AI difficulty
choices remain available. Selecting a player view changes fog and resource
display, not simulation ownership. The all-player view reveals the battlefield.

Observers can inspect units and move the camera, but cannot issue orders,
cancel production, unload cargo, change diplomacy or use gameplay cheats.
Both UI and native command paths enforce this. A watched match ends with
“Match ended”, without a player victory/defeat or campaign progress award.
Observer state and chosen view persist in saves. Older saves default to the
ordinary player role. UMS and multiplayer retain their existing roles.

Statistics are available during observation and replay playback. The panel
shows each player's minerals, gas, supply, completed workers and army count.
Select a row to inspect unit production, queues, research and upgrades.
Statistics refresh only while the panel is open and are rate-limited; they
do not alter the simulation, RNG or outgoing commands.

## Engine corrections

- An unfinished Nydus entrance can be cancelled normally. The free linked
  exit cannot produce a Drone or refund through cancellation.
- Transport unload placement excludes the invalid last coordinate at the
  map's playable edge.
- Long SCV construction movement checks obstacles crossed by the whole
  move, including short contours between its endpoints.

These correct reproducible OpenBW defects. Tests compare the old and new
code; this is not a claim of frame-perfect comparison against Blizzard's
closed-source executable. Simulation compatibility is bumped to 159.

## Background HD loading

Visible sprite requests and likely next frames are queued for a bounded
background decoder. Decoding happens outside the render cache lock. Duplicate
requests are merged and visible frames take priority. A cold miss temporarily
uses the corresponding Classic artwork so units and effects remain visible.
Ready HD frames keep the existing CPU/GPU rendering behavior.

Cache trimming, graphics changes and shutdown cancel stale work. In-use frames
remain valid while another material variant is prepared. The feature reduces
decoding stalls; it does not eliminate terrain draw calls, transparent tile
processing or starfield rendering cost. Cache limits are not globally raised.

## Replays and diagnostics

The replay reader accepts only explicitly supported Remastered container,
metadata, engine-limit and command formats. Unsupported variants produce an
error rather than guessing their simulation rules. See replays159.md for
the admitted formats, real recording checks and remaining fidelity limits.

Optional detailed diagnostics can be enabled from the existing Diagnostics
window. It is off by default. Bounded histories and rate-limited samples help
investigate frame stalls, order changes and long AI waits. These are diagnostic
hints; the logger never repairs units or changes game rules. Existing crash
information remains available. See DIAGNOSTICS159.md for cost and privacy scope.

## Validation and limits

The source archive includes source-bound test receipts and the scripts used
to regenerate the engine, build both Android ABIs and package the release.
VALIDATION.md lists the final checks. Actual game assets and external replay
recordings used privately are not distributed.

There is no physical-phone performance measurement, live wireless test or full
campaign playthrough in this release validation. Observer support is local
only. Remastered replay support is bounded, not a promise that every recording
will replay identically to retail StarCraft.
