#!/usr/bin/env python3
"""Original Dead Man's Orbit station layout (CC0-1.0).

Only classic terrain identifiers and original geometry are distributed. No game
pixels, tileset files, or extracted assets are embedded. The validation helper
reads caller-owned CV5/VF4 files to check every chosen tile and route sample.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
from collections import deque
from pathlib import Path

WIDTH = HEIGHT = 128
ERA = 1  # Space Platform.
TILE = 32
SEAT_CENTERS = ((768, 768), (3328, 768), (768, 3328), (3328, 3328))
HOLD_OFFSETS = tuple((x, -112) for x in (-256, -128, 0, 128, 256))
ACTION_OFFSETS = ((-224, 112), (0, 112), (224, 112))
ACTION_NAMES = ('redraw', 'commit', 'plan')
CORE = (2048, 2048)
PORTALS = ((2048, 256), (3840, 2048), (2048, 3840), (256, 2048))
ARMY_SPAWNS = ((1824, 1824), (2272, 1824), (1824, 2272), (2272, 2272))
# These variants are all 16/16 walkable minitiles at the same middle elevation.
# Variants 6 and 15 in the stock floor groups are empty and must never be used.
SAFE_VARIANTS = (0, 1, 2, 3, 4, 5)
FLOOR = 4
LIGHT = 6
VENT = 12
PANEL = 16
VOID = 2 * 16


def _tile(group: int, x: int, y: int, variant: bool = True) -> int:
    """Use matching left/right pieces of an isometric 64-pixel floor pair."""
    sub = SAFE_VARIANTS[((x // 2) * 11 + y * 7 + (x // 8) * 3) % len(SAFE_VARIANTS)] if variant else 0
    return ((group + (x & 1)) << 4) | sub


def layout_contract() -> dict:
    seats = []
    for player, (cx, cy) in enumerate(SEAT_CENTERS):
        holds = [(cx + dx, cy + dy) for dx, dy in HOLD_OFFSETS]
        actions = {name: (cx + dx, cy + dy) for name, (dx, dy) in zip(ACTION_NAMES, ACTION_OFFSETS)}
        seats.append({
            'player': player, 'center': (cx, cy), 'camera': (cx, cy),
            'room': (cx - 448, cy - 288, cx + 448, cy + 288),
            'home': (cx, cy), 'holds': holds, 'actions': actions,
            'banner': (cx, cy - 240), 'controlHalfSize': 32,
            'interactionBounds': (cx - 304, cy - 160, cx + 304, cy + 160),
            'locationBase': 10 + player * 10,
        })
    return {
        'map': 'Dead Man\'s Orbit — Poker Defense', 'width': WIDTH,
        'height': HEIGHT, 'era': ERA, 'tilePixels': TILE,
        'core': CORE, 'portals': PORTALS, 'armySpawns': ARMY_SPAWNS,
        'laneClearWidth': 768, 'seats': seats,
        'captureCenters': {'table': SEAT_CENTERS[0], 'arena': CORE, 'northGate': PORTALS[0]},
        'captureSize': (1536, 709),
        'geometryLicense': 'CC0-1.0',
    }


def terrain_tiles() -> list[int]:
    out = [VOID] * (WIDTH * HEIGHT)
    floor_mask = [False] * len(out)

    def set_tile(x: int, y: int, group: int, varied: bool = True):
        if 0 <= x < WIDTH and 0 <= y < HEIGHT:
            out[y * WIDTH + x] = _tile(group, x, y, varied)
            floor_mask[y * WIDTH + x] = True

    def rect(x0: int, y0: int, x1: int, y1: int, group: int, varied: bool = True):
        for y in range(max(0, y0), min(HEIGHT, y1)):
            for x in range(max(0, x0), min(WIDTH, x1)):
                set_tile(x, y, group, varied)

    # A wide four-gate defense floor, with an octagonal central casino deck.
    # The human card consoles remain separate walk regions, safe from wave AI.
    for y in range(4, HEIGHT - 4):
        for x in range(4, WIDTH - 4):
            dx, dy = abs(x * 32 + 16 - 2048), abs(y * 32 + 16 - 2048)
            cross = dx < 384 or dy < 384
            octagon = max(dx, dy) <= 768 and dx + dy <= 1152
            if cross or octagon:
                set_tile(x, y, FLOOR)
    # Pale beveled deck rim: floor-only, so the clear lanes have no invisible
    # blockers and the core's own building placement stays valid.
    edge = []
    for y in range(1, HEIGHT - 1):
        for x in range(1, WIDTH - 1):
            i = y * WIDTH + x
            if floor_mask[i] and any(not floor_mask[(y + dy) * WIDTH + x + dx]
                                     for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                edge.append((x, y))
    for x, y in edge:
        set_tile(x, y, LIGHT)

    # Orbital rings and a central vault dais, all at exactly the same elevation.
    for y in range(39, 89):
        for x in range(39, 89):
            if not floor_mask[y * WIDTH + x]:
                continue
            dx, dy = x * 32 + 16 - 2048, y * 32 + 16 - 2048
            d2 = dx * dx + dy * dy
            if 590**2 <= d2 <= 630**2:
                set_tile(x, y, LIGHT)
            elif 486**2 <= d2 <= 530**2:
                set_tile(x, y, PANEL)
            elif d2 <= 176**2:
                set_tile(x, y, LIGHT)
            elif 208**2 <= d2 <= 240**2:
                set_tile(x, y, PANEL)

    # Four large poker-suit inlays give the defense deck its casino identity.
    # They are painted floor, never collision objects or special gameplay tiles.
    suits = (
        (52, 52, ('.##.##.', '#######', '#######', '.#####.', '..###..', '...#...', '.......')),
        (76, 52, ('...#...', '..###..', '.#####.', '#######', '.#####.', '..###..', '...#...')),
        (52, 76, ('..###..', '..###..', '###.###', '#######', '###.###', '...#...', '..###..')),
        (76, 76, ('...#...', '..###..', '.#####.', '#######', '##.#.##', '...#...', '..###..')),
    )
    for sx, sy, shape in suits:
        rect(sx - 4, sy - 4, sx + 5, sy + 5, PANEL)
        for row, line in enumerate(shape):
            for column, mark in enumerate(line):
                if mark == '#':
                    set_tile(sx - 3 + column, sy - 3 + row, LIGHT)

    # Center lane markings and broad inward-pointing chevrons make the enemy
    # entrances legible on the minimap as well as at battle zoom.
    for distance in (800, 1120, 1440):
        for direction in range(4):
            for row in range(4):
                for arm in (-1, 1):
                    lateral = arm * row
                    along = distance // 32 + row
                    if direction == 0:
                        x, y = 64 + lateral, 64 - along
                    elif direction == 1:
                        x, y = 64 + along, 64 + lateral
                    elif direction == 2:
                        x, y = 64 + lateral, 64 + along
                    else:
                        x, y = 64 - along, 64 + lateral
                    if floor_mask[y * WIDTH + x]:
                        set_tile(x, y, LIGHT)
    for px, py in PORTALS:
        tx, ty = px // 32, py // 32
        rect(tx - 5, ty - 3, tx + 5, ty + 3, PANEL)
        rect(tx - 4, ty - 2, tx + 4, ty + 2, LIGHT)
        rect(tx - 2, ty - 1, tx + 2, ty + 1, FLOOR)

    # Four private casino tables: mirrored outer detailing but identical,
    # predictable left-to-right card ordering for every player.
    for player, (cx, cy) in enumerate(SEAT_CENTERS):
        tx, ty = cx // 32, cy // 32
        rect(tx - 14, ty - 9, tx + 14, ty + 9, LIGHT)
        rect(tx - 13, ty - 8, tx + 13, ty + 8, PANEL)
        rect(tx - 12, ty - 7, tx + 12, ty + 7, FLOOR)
        # Table trim and quiet floor under the card HUD.
        rect(tx - 10, ty - 6, tx + 10, ty - 5, LIGHT)
        rect(tx - 10, ty + 6, tx + 10, ty + 7, LIGHT)
        # Five light card sockets with a distinct dark notch at their top edge.
        for dx, dy in HOLD_OFFSETS:
            hx, hy = (cx + dx) // 32, (cy + dy) // 32
            rect(hx - 1, hy - 1, hx + 2, hy + 2, LIGHT)
            set_tile(hx, hy - 1, PANEL)
        # The three lower action pads have different floor shapes. The dealer
        # stands between rows, never crossing COMMIT on the way to a HOLD pad.
        for i, (dx, dy) in enumerate(ACTION_OFFSETS):
            ax, ay = (cx + dx) // 32, (cy + dy) // 32
            rect(ax - 2, ay - 1, ax + 2, ay + 2, PANEL)
            if i == 0:  # Redraw: paired vent grilles, fully walkable.
                rect(ax - 1, ay, ax + 1, ay + 1, VENT, False)
            elif i == 1:  # Commit: a clear silver launch pad.
                rect(ax - 1, ay - 1, ax + 1, ay + 2, LIGHT)
            else:  # Plan: three small ledger marks.
                for mark in (-1, 0, 1):
                    set_tile(ax + mark, ay, LIGHT)
        # Dealer home uses a small compass mark, not a walk-blocking object.
        for dx, dy in ((-1, 0), (0, -1), (1, 0), (0, 1)):
            set_tile(tx + dx, ty + dy, PANEL)
        # Ventilation and panel dividers sit beyond every control path.
        for sx in (-1, 1):
            rect(tx + sx * 11 - (1 if sx < 0 else 0), ty - 5,
                 tx + sx * 11 + (0 if sx < 0 else 1), ty + 5, VENT, False)
        # The top owned beacon supplies the seat's player color. Repeated silver
        # pips under it also identify seats without relying solely on color.
        for pip in range(player + 1):
            set_tile(tx - player + pip * 2, ty - 8, FLOOR)
    return out


def decorative_sprites() -> list[dict]:
    """Stock Space Platform doodads, rendered as noninteractive THG2 sprites.

    IDs were checked against the supplied sprites.dat/images.dat and actual
    first-frame GRP art: green ticker panels66/67, red house signs68/71,
    small lamps74, and dishes56/57. These create no CUnits, collision bounds,
    player supply, army strength, resource costs, or selectable fake controls.
    """
    rows = []
    def add(sprite, x, y, role):
        rows.append({'sprite': sprite, 'position': (x, y), 'owner': 11,
                     'flags': 0x1000, 'role': role})
    for player, (cx, cy) in enumerate(SEAT_CENTERS):
        add(66 + player % 2, cx - 352, cy, 'table odds display')
        add(68 if player < 2 else 71, cx + 352, cy, 'table house neon')
        add(56 if player % 2 == 0 else 57,
            cx + (-416 if player % 2 == 0 else 416), cy - 224, 'station dish')
        for dx in (-384, 384):
            add(74, cx + dx, cy + 224, 'table corner light')
    # Signs stand clear of every portal spawn area and principal lane center.
    for y in (448, 1056, 3040, 3648):
        add(67, 1664, y, 'approach ticker')
        add(71, 2432, y, 'approach house sign')
    for x in (448, 1056, 3040, 3648):
        add(66, x, 1664, 'approach ticker')
        add(68, x, 2432, 'approach house sign')
    for x, y in ((1408, 1408), (2688, 1408), (1408, 2688), (2688, 2688)):
        add(56 if x < 2048 else 57, x, y, 'orbital tracking dish')
    for x, y in ((1632, 1792), (2464, 1792), (1632, 2304), (2464, 2304),
                 (1792, 1632), (2304, 1632), (1792, 2464), (2304, 2464)):
        add(74, x, y, 'vault ring light')
    return rows


def decorative_bytes() -> bytes:
    return b''.join(struct.pack('<HHHBBH', row['sprite'], *row['position'],
                                row['owner'], 0, row['flags'])
                    for row in decorative_sprites())


def terrain_bytes() -> bytes:
    values = terrain_tiles()
    return struct.pack('<' + 'H' * len(values), *values)


def _tile_traits(cv5: bytes, vf4: bytes, raw: int) -> tuple[bool, bool, set[int]]:
    group, sub = raw >> 4, raw & 15
    if group * 52 + 52 > len(cv5):
        raise ValueError(f'CV5 group out of range: {raw}')
    flags = struct.unpack_from('<H', cv5, group * 52 + 2)[0]
    mega = struct.unpack_from('<H', cv5, group * 52 + 20 + sub * 2)[0]
    if mega * 32 + 32 > len(vf4):
        raise ValueError(f'VF4 megatile out of range: {raw}')
    pieces = struct.unpack_from('<16H', vf4, mega * 32)
    walk = all(flag & 1 for flag in pieces)
    return walk, not bool(flags & 0x80), {flag & 14 for flag in pieces}


def validate_geometry(cv5: bytes, vf4: bytes) -> dict:
    tiles = terrain_tiles(); traits = {t: _tile_traits(cv5, vf4, t) for t in set(tiles)}
    walk = [traits[t][0] for t in tiles]
    assert not traits[VOID][0]
    assert all(w and elevation == {2} for t, (w, _, elevation) in traits.items() if t != VOID)
    def walkable(p):
        x, y = p[0] // 32, p[1] // 32
        return 0 <= x < WIDTH and 0 <= y < HEIGHT and walk[y * WIDTH + x]
    def component(p):
        start = (p[0] // 32, p[1] // 32); seen = {start}; queue = deque([start])
        while queue:
            x, y = queue.popleft()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                at = (x + dx, y + dy)
                if at not in seen and 0 <= at[0] < WIDTH and 0 <= at[1] < HEIGHT and walk[at[1] * WIDTH + at[0]]:
                    seen.add(at); queue.append(at)
        return seen
    arena = component(CORE)
    assert all((x // 32, y // 32) in arena for x, y in PORTALS + ARMY_SPAWNS)
    paths = []
    seats = layout_contract()['seats']
    for seat in seats:
        cx, cy = seat['home']; console = component((cx, cy)); assert not console.intersection(arena)
        left, top, right, bottom = seat['room']
        assert all(walk[y * WIDTH + x] for y in range(top // 32, bottom // 32) for x in range(left // 32, right // 32))
        pads = [*seat['holds'], *seat['actions'].values()]
        assert all((x // 32, y // 32) in console for x, y in pads)
        for destination, (px, py) in enumerate(pads):
            # Sample every pixel-length step: no other 64×64 trigger square may
            # be crossed by an ordinary direct order from home to this control.
            count = max(abs(px-cx), abs(py-cy))
            for step in range(count + 1):
                x, y = cx + (px-cx)*step/count, cy + (py-cy)*step/count
                assert walkable((int(x), int(y)))
                for other, (ox, oy) in enumerate(pads):
                    if other != destination:
                        assert not (abs(x-ox) <= 32 and abs(y-oy) <= 32), (seat['player'], destination, other)
            paths.append({'player': seat['player'], 'destination': destination, 'start': (cx, cy), 'end': (px, py)})
    return {'passed': True, 'tiles': len(tiles), 'uniqueRawTiles': sorted(traits),
            'walkableTiles': sum(walk), 'arenaConnectedTiles': len(arena),
            'privateConsoleRegions': 4, 'controlPaths': paths,
            'allPlayableMinitilesWalkable': True, 'playableElevation': 'middle',
            'coreBuildable': traits[tiles[64*WIDTH+64]][1],
            'terrainSha256': hashlib.sha256(terrain_bytes()).hexdigest(),
            'decorativeSprites': len(decorative_sprites()),
            'decorativeSha256': hashlib.sha256(decorative_bytes()).hexdigest()}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cv5', type=Path, required=True)
    p.add_argument('--vf4', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a=p.parse_args(); result=validate_geometry(a.cv5.read_bytes(), a.vf4.read_bytes())
    result.update(sourceSha256={str(Path(__file__).resolve()): hashlib.sha256(Path(__file__).read_bytes()).hexdigest()},
                  inputSha256={str(f.resolve()): hashlib.sha256(f.read_bytes()).hexdigest() for f in (a.cv5,a.vf4)},
                  layout=layout_contract())
    a.output.parent.mkdir(parents=True,exist_ok=True); a.output.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps({k:result[k] for k in ('passed','tiles','walkableTiles','privateConsoleRegions','terrainSha256')}))

if __name__ == '__main__':main()
