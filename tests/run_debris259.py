#!/usr/bin/env python3
"""Reproduce #29 with synthetic textures and compare CPU vs. Mesa GLES."""
import argparse
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from run_render165 import foliage_fixture

ROOT = Path(__file__).resolve().parents[1]


def fixture(root):
    foliage_fixture(root)
    catalog = bytearray((root / "tileset/foliage.bin").read_bytes())
    for i in range(79):
        # Center each mark within its own tile. The test isolates placement
        # from the imported art, its jitter and its footprint.
        struct.pack_into("<9fI", catalog, i * 60, 1, 1, 0, .5, .5, .5, .5, 1, 1, 1)
    (root / "tileset/foliage.bin").write_bytes(catalog)
    kinds = [(76,), (77,), (78,), (76, 77, 78), (75,), (62, 63), (49,), (), (76, 77, 78)]
    table = bytearray(struct.pack("<III", len(kinds), 79, 10))
    for row, ids in enumerate(kinds):
        mask = bytearray(10)
        for kind in ids:
            mask[kind // 8] |= 0x80 >> (kind % 8)
        table.extend(struct.pack("<f", 0 if row == 8 else 100) + mask)
    for name in ("badlands", "platform"):
        (root / f"tileset/{name}.fol").write_bytes(table)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, help="Extracted StarDroid 1.9.77 source")
    parser.add_argument("--include", type=Path, help="Directory containing EGL, GLES2, GLES3 and KHR")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        fixture(work)
        inc = args.include
        if inc is None:
            headers = ROOT / ".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/include"
            if headers.exists():
                inc = work / "headers"
                inc.mkdir()
                for folder in ("EGL", "GLES2", "GLES3", "KHR"):
                    (inc / folder).symlink_to(headers / folder, target_is_directory=True)
        env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE="1", LP_NUM_THREADS="2")
        for tree, mode in ((args.baseline, "previous"), (ROOT, "current")):
            if tree is None:
                continue
            exe = work / mode
            cmd = [os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-pthread", "-DUSE_OZONE",
                   "-I" + str(tree / "tests")]
            if inc:
                cmd.append("-I" + str(inc))
            subprocess.run(cmd + [ROOT / "tests/native_debris259.cpp", tree / "native/gpu_renderer.cpp",
                                   "-l:libGL.so.1", "-l:libEGL.so.1", "-o", exe], check=True)
            subprocess.run([exe, work, mode], env=env, check=True)


if __name__ == "__main__":
    main()

