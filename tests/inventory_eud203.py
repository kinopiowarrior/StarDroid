#!/usr/bin/env python3
"""Inspect every supplied SCRECBIN pair for an active Windows EUD or AI recording."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
from compare_native_recording198 import recording, state_hash


def inventory(root):
    empty = {10: bytes(19), 11: bytes(4)}
    totals = Counter()
    active, unknown, ai = [], [], []
    files = sorted(root.rglob('*.screc'))
    if not files:
        raise ValueError('No native .screc recordings')
    for path in files:
        with path.open('rb') as stream:
            head = stream.read(32)
            count, = struct.unpack_from('<I', head, 20)
            if count < 1 or count > 16:
                raise ValueError('Unsupported sample set')
            ids = struct.unpack('<'+'I'*count, stream.read(4*count))
        if 12 in ids:
            ai.append(path.name)
        observed = Counter()
        def inspect(frame, sample, stable, status, tick, storage, payload):
            if status:
                observed['unavailable'] += 1
                return
            if payload == (state_hash(sample,empty[sample]) if storage else empty[sample]):
                observed[f'empty{sample}'] += 1
            elif storage:
                observed['indeterminateDigest'] += 1
            elif sample == 11 or struct.unpack_from('<Q',payload,4)[0]:
                observed['active'] += 1
            else:
                observed['nonzeroModeWithoutEmulator'] += 1
        recording(path, path.with_suffix('.rep').read_bytes(), 2**63-1, selected=empty, observe=inspect)
        if observed['active']:
            active.append(path.name)
        if observed['indeterminateDigest']:
            unknown.append(path.name)
        totals.update(observed)
    return {'pairedWindowsRecordings': len(files), 'observations': dict(totals),
            'activeEudRecordings': active, 'unresolvedEudDigests': unknown,
            'recordingsWithAiSample12': ai}


if __name__ == '__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('native_replay_directory', type=Path)
    args=p.parse_args()
    print(json.dumps(inventory(args.native_replay_directory), indent=2))
