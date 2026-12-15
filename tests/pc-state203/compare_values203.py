#!/usr/bin/env python3
"""List field differences between PC-verified checkpoints and an independent SDSTATE1 dump."""
import argparse
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))
from compare_state203 import fields, read_observations


def unpack_fields(kind, data):
    if kind != 9:
        return dict(fields(kind, data))
    # The upstream trigger writer stores waits in player order, then session flags.
    values = struct.unpack('<H' + 'BI' * 8 + 'IIBB', data)
    names = ['cycle']
    for player in range(8):
        names.extend((f'players[{player}].waiting', f'players[{player}].timer'))
    names.extend(('localPlayer', 'stormPlayer', 'multiplayer', 'replay'))
    return dict(zip(names, values, strict=True))


def differences(reference, actual, examples):
    expected = dict(read_observations(reference))
    result = []
    for frame, observed in read_observations(actual):
        if frame not in expected:
            continue
        for kind, wanted in expected.pop(frame).items():
            present = observed.get(kind)
            if present == wanted:
                continue
            if present is None:
                result.append(dict(frame=frame, sample=kind, status='sample absent'))
                continue
            pc, run = unpack_fields(kind, wanted), unpack_fields(kind, present)
            keys = [key for key in dict.fromkeys((*pc, *run)) if pc.get(key) != run.get(key)]
            result.append(dict(frame=frame, sample=kind, differentFields=len(keys), examples=[
                dict(field=key, windows=pc.get(key), actual=run.get(key)) for key in keys[:examples]]))
    result.extend(dict(frame=frame, status='frame absent') for frame in expected)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('verified', type=Path)
    parser.add_argument('actual', type=Path)
    parser.add_argument('--examples', type=int, default=12)
    args = parser.parse_args()
    print(json.dumps(differences(args.verified, args.actual, args.examples), indent=2))
