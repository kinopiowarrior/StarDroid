"""Exercise the actual placement and HD tint paths with locally generated art.

Pass --gles-include pointing to a host EGL/GLES include tree to also compare
the production GLES 3 output with the software reference, pixel for pixel.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--gles-include", type=Path)
options = parser.parse_args()

with tempfile.TemporaryDirectory(prefix="stardroid-visual-") as temporary:
    work = Path(temporary)
    smacker = work / "smacker.o"
    subprocess.run([os.environ.get("CC", "cc"), "-O2", "-c",
                    root / "vendor/libsmacker/smacker.c", "-o", smacker], check=True)
    engine = root / "native-engine"
    flags = ["-std=c++17", "-O0", "-g0", "-pthread", "-DOPENBW_ENABLE_UI",
             "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER"]
    sources = [root / "tests/native_world_visual210.cpp", root / "native/generated/wasm_backend.cpp"]
    libs = []
    if options.gles_include:
        flags.extend(["-DWORLD_VISUAL_GLES210", "-DUSE_OZONE", "-I", options.gles_include.resolve()])
        sources.append(root / "native/gpu_renderer.cpp")
        libs.extend(["-l:libGL.so.1", "-l:libEGL.so.1"])
    exe = work / "world-visual"
    subprocess.run([os.environ.get("CXX", "c++"), *flags, "-I", engine, "-I", engine / "ui",
                    "-I", engine / "web", *sources, smacker, *libs, "-o", exe], check=True)
    subprocess.run([exe, work / "fixture"], check=True,
                   env={**os.environ, "LIBGL_ALWAYS_SOFTWARE": "1"})
