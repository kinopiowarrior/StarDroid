#!/usr/bin/env python3
"""Compare only the static scenery decision in a caller-provided 1.16.1 EXE.

Requires pefile and Unicorn. Each case uses a fresh synthetic exploration grid.
No game assets or executable bytes are stored with the results.
"""
import argparse
import hashlib
import os
from pathlib import Path
import random
import struct
import subprocess
import tempfile

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EDI, UC_X86_REG_ESP

EXE_SHA = "ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46"
ROOT = Path(__file__).resolve().parents[1]


def pc(exe):
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != EXE_SHA:
        raise ValueError("Expected the supported StarCraft 1.16.1 executable")
    pe = pefile.PE(data=raw, fast_load=True)
    image = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x300000)
    cpu.mem_write(0x400000, image)
    cpu.mem_map(0x800000, 0x10000)
    obj, sprite, tiles, stack = 0x800000, 0x800100, 0x801000, 0x80f000
    cpu.mem_write(obj+12, struct.pack("<I", sprite))
    cpu.mem_write(0x57f1d4, struct.pack("<HH",16,16))
    cpu.mem_write(0x6d1260, struct.pack("<I",tiles))
    cpu.mem_write(0x6d0f14, bytes(4))
    cpu.mem_write(0x6d0f1c, bytes(4))
    # Stop at the other sprite path or just before PC assigns AL to the sprite.
    # The latter includes the original rectangle math and tile aggregation.
    reached = []
    def stop(uc, address, size, data):
        reached.append(address)
        uc.emu_stop()
    for addr in (0x4877b0,0x48774e):
        cpu.hook_add(UC_HOOK_CODE,stop,begin=addr,end=addr)

    def run(kind, x, y, w, h, explored):
        reached.clear()
        cpu.mem_write(sprite+8,struct.pack("<H",kind))
        cpu.mem_write(sprite+18,struct.pack("<BBhh",w,h,x,y))
        grid = bytearray([255,255,0,0]*256)
        grid[1::4] = explored
        cpu.mem_write(tiles,bytes(grid))
        cpu.reg_write(UC_X86_REG_EDI,obj)
        cpu.reg_write(UC_X86_REG_ESP,stack)
        cpu.emu_start(0x488020,0,timeout=1000000,count=5000)
        if reached == [0x4877b0]:
            return None
        if reached != [0x48774e]:
            raise RuntimeError("PC did not reach the exploration decision")
        return cpu.reg_read(UC_X86_REG_EAX) & 255
    return run


def cases():
    # Try each individual tile on and beyond all four sides of a tree.
    for y in range(16):
        for x in range(16):
            cells = bytearray([255]*256)
            cells[16*y+x] ^= 1 << (x%8)
            yield 256,272,128,224,cells
    rng = random.Random(260)
    for w,h in [(1,1),(31,32),(32,32),(33,63),(64,96),(96,127),(128,192),(128,224),(224,128),(255,255)]:
        for x in [0,1,31,32,63,255,416,480,511]:
            for y in [0,15,32,64,257,411,480,511]:
                cells = bytearray([255]*256)
                for _ in range(36):
                    cells[rng.randrange(256)] &= ~(1 << rng.randrange(8))
                yield x,y,w,h,cells


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("executable",type=Path)
    oracle = pc(parser.parse_args().executable)
    for kind in range(517):
        static = oracle(kind,256,272,128,224,bytes([255]*256)) is not None
        if static != (kind <= 129 or 386 <= kind <= 480):
            raise AssertionError(("sprite classification",kind))
    print("PC scenery classification checked across 517 sprite IDs")
    inputs = list(cases())
    expected = [oracle(417,*row) for row in inputs]
    with tempfile.TemporaryDirectory() as tmp:
        test = Path(tmp)/"scenery-mask"
        subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-O2",
                        ROOT/"tests/scenery_mask260.cpp","-o",test],check=True)
        lines = [" ".join(map(str,(*row[:4],*row[4]))) for row in inputs]
        actual = list(map(int,subprocess.check_output([test],input="\n".join(lines),text=True).split()))
    if len(actual) != len(expected):
        raise AssertionError("Missing comparison results")
    for n,(a,b) in enumerate(zip(actual,expected)):
        if a != b:
            raise AssertionError((n,inputs[n][:4],a,b))
    print(f"PASS {len(actual)} PC rectangles, {len(actual)*8} player decisions")


if __name__ == "__main__":
    main()
