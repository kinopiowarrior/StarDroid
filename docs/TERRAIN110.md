# Shared terrain compatibility — test110

This fixes missing newer terrain definitions independently of EUD. It applies
to ordinary UMS, EUD, and other maps using the same terrain loader. It does not
change map archives, unit creation commands, collision rules, or placement
requirements.

## Cause and result

The original Poker Defense 7.1 map attempts to create five ground Reavers at
frame 482. Their pads use Ice tiles 32082 and 32323. Classic BrooDat contains 1415
Ice groups; these tiles belong to groups 2005 and 2020. Previously they fell back
to unwalkable tile 0, and normal Create Unit placement rejected the Reavers.
Official newer definitions identify them as megatiles 7030 and 7077, both
unbuildable but fully walkable high ground (all sixteen VF4 values are 5).

The fix extends verified classic definitions using the complete newer delta,
not a Poker map exception. It supports seven expanded tilesets; Installation
has no newer terrain delta. All previously populated classic groups and the
entire classic VF4 prefix are unchanged in the official reference.

| Tileset | Changed/new groups | Added megatiles |
| --- | ---: | ---: |
| Badlands |314|1328|
| Space Platform |624|2656|
| Installation |0|0|
| Ashworld |156|664|
| Jungle |468|1992|
| Desert |780|3320|
| Ice |624|2656|
| Twilight |780|3320|

Modern mode requires at least one positively identified nonempty tile in a
new group. Only then are formerly empty classic groups given newer geometry.
Old maps that deliberately use empty classic groups stay unchanged. Unknown
invalid IDs still resolve to the existing safe fallback. Exact classic CV5, VF4, VX4 and VR4 fingerprints are required, and
caller-supplied newer definitions take precedence for geometry. Imports mixing
newer geometry with insufficient older graphics fail with a clear mismatch
error before drawing. The six established Twilight pieces retain their original test94
route when they are the only newer pieces present.

The original-map scan identifies newer populated terrain in Poker, Universe,
Tank Defense Kai, Eevee, 336 Bound, Data Rescue, Operation Blackout and Training.
That is coverage of the underlying terrain issue, not a completed playthrough
claim for each map.

## Rendering and save behavior

Collision, elevation, buildability, ramp flags, local placement queries and
initial path-region construction use verified exact geometry. Graphics and
minimap previews use generated recipes selecting existing caller-owned classic
minitiles. New artwork is approximated; no pixels, original game archives or
downloaded reference assets are shipped. The native renderer and Android map
preview share these recipes and require matching classic art fingerprints.

Protected maps may overlay multiple MTXM sections. Mode selection resets when
a later section removes the newer-ID evidence, and path regions are built only
from final terrain. Maps consisting only of formerly empty classic groups cannot be identified
as newer terrain without a newer-ID marker; they retain classic semantics.
Raw EUD terrain writes retain their established separate
local/cache/path behavior; writing a new ID alone does not switch the loaded
map between classic and newer definitions. this feature does not invent automatic path rebuilding.
EUD reads and edits of the imported CV5/VF4/VX4 byte arrays remain bounded to
the caller's imported data. Derived compatibility records are not new arbitrary
memory allocations.

Maps using the new definitions receive a selective terrain asset-signature
salt. Their old saves cannot safely restore cached unwalkable tiles and path
regions; they require a fresh match. Unaffected maps and the established
six-piece Twilight-only route keep their previous signatures and internal
megatile indices. Current saves and replays must use test110 on all devices.

## Reference provenance

All eight CV5/VF4 files were retrieved from Blizzard's public free-classic CDN
for build 1.23.10.13515, configuration 864772b9ff94f6d372aa4ee90ee2f8ab. The
configuration, encoding, root content keys, BLTE checksums and extracted file
MD5/SHA256 identities were verified. See `validation/terrain110-reference.json`.
Every CV5 is byte-identical to the developer reference repository
[dada78641/bwmapgfx](https://github.com/dada78641/bwmapgfx), revision
997130ec718841ef74e0aafe29a193aa66bec975. That repository supplied visual
reference files solely for deriving classic-index recipes.

`tests/generate_terrain110.py` regenerates functional deltas and native recipes
from caller-supplied classic assets, official modern CV5/VF4 and reference
artwork. `tests/generate_terrain110_preview.py` emits matching Java preview
recipes. Numerical generation identities are recorded in
`validation/terrain110-generation.json`. Reference binary assets are excluded.

## Validation

`tests/run_terrain110.py` compares every one of 32,768 possible raw tile IDs in
each of eight tilesets against the official modern definitions: 262,144 tiles
and 4,194,304 minitiles. It checks complete flags, walkability, sight height,
ordinary UMS operation without EUD, modern asset precedence, classic empty
terrain, altered-fingerprint rejection, protected MTXM overlay reset, and
retained six-piece Twilight indices. The actual native renderer is also tested
for recipe offsets, pixel bounds and safe rejection of mismatched imports.
`tests/run_terrain_preview110.py` checks
the actual Java preview and its cache behavior. Poker's actual authored card
exchange, save and replay are assessed separately in `validation/eud-poker110.json`.

The native gate does not establish physical Android controls, full community
map wins, unsupported custom tileset assets, or a Windows execution environment.
