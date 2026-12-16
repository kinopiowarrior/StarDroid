#!/usr/bin/env python3
"""Check stock CV5 overlays against PC 1.16.1's original exploration routine."""
import argparse
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile
from compare_scenery260 import pc, ROOT
from run_scenery261 import SETS, placements


def masks(x, y):
    # Different sight boundaries for all eight players in the same invocation.
    yield bytes([255])*256
    yield bytes(256)
    for horizontal in (True, False):
        for sign in (-1, 1):
            for shift in (0, 3):
                cells = bytearray([255])*256
                for tile in range(256):
                    d = tile%16 - x//32 if horizontal else tile//16 - y//32
                    for viewer in range(8):
                        if d*sign > viewer-shift:
                            cells[tile] &= ~(1 << viewer)
                yield cells


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable", type=Path)
    parser.add_argument("sprites", type=Path, help="Classic arr/sprites.dat")
    parser.add_argument("cv5", type=Path, help="Folder containing the eight stock CV5 tables")
    args = parser.parse_args()
    check = pc(args.executable)
    images = struct.unpack_from("<517H", args.sprites.read_bytes())
    catalog = (ROOT/"native/remastered/catalog.h").read_text()
    dims = {int(i): (min(255,int(w)),min(255,int(h))) for i,w,h in
            re.findall(r'\{(\d+), \d+, (\d+), (\d+), \d+, "main_', catalog)}
    inputs, expected = [], []
    for name in SETS:
        items = placements((args.cv5/(name+".cv5")).read_bytes())
        for group, sprite, width, height in items:
            x, y = 256 + (width%2)*16, 256 + (height%2)*16
            w, h = dims[images[sprite]]
            for cells in masks(x, y):
                inputs.append(' '.join(map(str,(x,y,w,h,*cells))))
                expected.append((name,group,sprite,check(sprite,x,y,w,h,cells)))
        print(name,len(items),"placements",flush=True)
    with tempfile.TemporaryDirectory() as tmp:
        test = Path(tmp)/"mask"
        subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-O2",
                        ROOT/"tests/scenery_mask260.cpp","-o",test],check=True)
        actual = subprocess.check_output([test],input="\n".join(inputs),text=True).split()
    if len(actual) != len(expected) or len(actual) != 3210:
        raise AssertionError("Incomplete stock scenery coverage")
    for row, mask in zip(expected, actual):
        if int(mask) != row[-1]:
            raise AssertionError((row,mask))
    print("PASS",len(actual),"rectangles,",len(actual)*8,"PC player decisions")


if __name__ == "__main__":
    main()
