#!/usr/bin/env python3
"""Render a small test map with the caller's own Classic graphics."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile
from create_ums_fixtures89 import chunk, defaults, mpq, strings, unit

ROOT = Path(__file__).resolve().parents[1]


def ice_map(out):
    terrain = bytearray(struct.pack("<H", 58) * 4096)
    struct.pack_into("<HH", terrain, 2 * (32*64 + 31), 1137*16, 1137*16+1)
    tree = struct.pack("<HHHBBH", 417, 1024, 1040, 11, 0, 0x1000)
    sections = {
        "VER ": struct.pack("<H", 205), "TYPE": b"RAWB", "DIM ": struct.pack("<HH",64,64),
        "ERA ": struct.pack("<H",6), "OWNR": bytes([6,5]+[0]*9+[7]), "SIDE": bytes([1]*11+[7]),
        "STR ": strings(["Ice tree","Scenery regression"]), "SPRP": struct.pack("<HH",1,2),
        "FORC": bytes(20), "VCOD": bytes(1040), "MTXM": terrain, "THG2": tree,
        "MASK": bytes(4096), "COLR": bytes(range(8)), "MRGN": bytes(5100),
        "TRIG": b"", "UPRP": bytes(1280), **defaults(), "UNIT": unit(7,0,128,128,1),
    }
    out.write_bytes(mpq(b"".join(chunk(k,v) for k,v in sections.items())))


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("core", type=Path)
    p.add_argument("--include", type=Path, help="EGL and GLES header root")
    p.add_argument("--tree", type=Path, default=ROOT, help="Prepared source checkout")
    args = p.parse_args()
    tree = args.tree.resolve()
    engine = tree / "native-engine"
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        ice_map(work/"ice.scx")
        inc = args.include
        headers = ROOT/".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include"
        if inc is None and headers.is_dir():
            inc = work/"include"
            inc.mkdir()
            for name in ("EGL","GLES2","GLES3","KHR"):
                (inc/name).symlink_to(headers/name, target_is_directory=True)
        subprocess.run(["gcc","-O2","-c",tree/"vendor/libsmacker/smacker.c","-o",work/"smacker.o"],check=True)
        cmd = [os.environ.get("CXX","g++"),"-std=c++17","-O0","-pthread","-DOPENBW_ENABLE_UI",
               "-DOPENBW_NO_SDL_IMAGE","-DOPENBW_NO_SDL_MIXER","-DUSE_OZONE"]
        if inc:
            cmd.append("-I"+str(inc))
        for path in (tree/"tests",engine,engine/"ui",engine/"web"):
            cmd.append("-I"+str(path))
        subprocess.run(cmd+[ROOT/"tests/native_scenery260.cpp",tree/"native/generated/wasm_backend.cpp",
                            tree/"native/gpu_renderer.cpp",work/"smacker.o","-l:libGL.so.1","-l:libEGL.so.1",
                            "-o",work/"test"],check=True)
        subprocess.run([work/"test",args.core.resolve(),work/"ice.scx"],check=True,
                       env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE="1",LP_NUM_THREADS="2"))


if __name__ == "__main__":
    main()
