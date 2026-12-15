# Dead Man’s Orbit layout

`scripts/orbit_layout118.py` creates the original 128 × 128 Space Platform
terrain and its noninteractive decorations. The map generator imports this
helper; it does not copy a commercial scenario or package extracted art.
The authored geometry is CC0-1.0. Stock terrain and sprite identifiers are
resolved from the player's own game files.

## Play space

The four private casino tables occupy separate walk regions at `(768,768)`,
`(3328,768)`, `(768,3328)` and `(3328,3328)`. This keeps enemy waves away from
the card controls. Each table has a completely walkable 896 × 576 room.
The Dealer starts between the five HOLD controls and three action controls,
so a direct movement order from home to any control never crosses another
control's trigger rectangle. Card ordering remains left to right for every
seat rather than mirroring the interface.

| Control | Offset from the Dealer's home |
| --- | --- |
| HOLD 1–5 | x = −256, −128, 0, 128, 256; y = −112 |
| REDRAW | −224, +112 |
| PLAY | 0, +112 |
| PLAN | +224, +112 |

The visual control envelope is 608 × 320 world pixels. The owned banner at
`(0,−240)` marks the seat; floor pips also distinguish the four tables.

Four 768-pixel-wide approaches lead to the shared Vault at `(2048,2048)`.
The octagonal center deck has an orbital ring, four large poker-suit floor
inlays, and a bright central dais. Broad chevrons point from each portal
toward the objective. Army spawn points occupy the four inner quadrants.
All lanes and table controls remain at one terrain elevation.

Forty-eight stock THG2 sprites supply green ticker signs, red house signs,
tracking dishes, and lamps. They are pure sprites: no CUnits, collision,
selection targets, supply, resource cost, or army-strength contribution.
The interactive controls themselves are created separately by the map.

## Validation and visual coverage

The helper's validator reads caller-owned Space Platform CV5 and VF4 files.
It verifies every selected megatile, all 16 minitiles per playable tile,
common elevation, table-room walkability, connected portal/army routes,
separation of the four console regions, and all 32 home-to-control paths.
It also rejects a path crossing another control's activation square.

The authored map has 7,524 walkable tiles, including a 5,508-tile connected
arena and four separate console regions. Only validated floor variants
0–5 are used; empty stock variants are excluded. The Vault's terrain is
buildable. Rendering alone is not used to infer walkability.

Reproduce the geometry check after extracting those two files locally:

```sh
python3 scripts/orbit_layout118.py \
  --cv5 /path/to/platform.cv5 \
  --vf4 /path/to/platform.vf4 \
  --output build-native/orbit-layout118/geometry.json
```

Actual native player-view captures confirm that all eight controls and the
Dealer fit at 1× view scale, and that the decorations do not obscure the
direct control paths. Raw native frames omit Android's Java text and bottom
HUD; the production HUD overlay is checked separately by the release QA.
This statement does not claim that every zoom level shows the complete
control room at once.
