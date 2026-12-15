#!/usr/bin/env python3
"""Check authored scenery eligibility and timing using generated, distributable textures."""
from pathlib import Path
import os
import argparse
import struct
import subprocess
import tempfile

from run_render165 import foliage_fixture

HERE = Path(__file__).resolve().parent

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--pack', type=Path, help='Also check the user-imported Space Platform assets')
args = parser.parse_args()

with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    foliage_fixture(root)
    catalog = root / 'tileset/foliage.bin'
    types = bytearray(catalog.read_bytes())
    # Kinds 0 and 7 both have four distinct frames in the atlas. Only 7 animates.
    types[7 * 60 + 40] = 5
    catalog.write_bytes(types)

    # 117/118 are Space Platform megatiles near the starting Marines in The Hammer Falls.
    # These one-bit masks are fixtures. Each byte's leftmost bit is its first type.
    table = bytearray(struct.pack('<III', 120, 79, 10))
    for tile in range(120):
        mask = bytearray(10)
        if tile == 117:
            mask[0] = 0x80
        elif tile == 118:
            mask[0] = 0x01
        elif tile == 119:
            mask[9] = 0x01  # Padding for type 79, beyond the 79 valid records.
        table.extend(struct.pack('<f', 100) + mask)
    (root / 'tileset/platform.fol').write_bytes(table)
    probe = root / 'probe'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', '-O2',
                    str(HERE / 'native_foliage209.cpp'), '-o', str(probe)], check=True)
    subprocess.run([str(probe), str(root), *([str(args.pack)] if args.pack else [])], check=True)
