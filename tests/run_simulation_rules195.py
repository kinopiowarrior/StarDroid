#!/usr/bin/env python3
"""Exercise 1.9.15 simulation rules and external replay loading using original Classic data."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", required=True, type=Path)
    parser.add_argument("--cxx", default=os.environ.get("CXX"))
    parser.add_argument("--output", type=Path)
    options = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    core = options.core.resolve()
    for name in ["StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq"]:
        if not (core / name).is_file():
            parser.error(f"Missing core file: {name}")
    ndk_host = root / ".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
    cxx = options.cxx or (str(ndk_host) if ndk_host.exists() else shutil.which("c++"))
    if not cxx:
        parser.error("A host C++17 compiler is required")
    runs = []
    with tempfile.TemporaryDirectory(prefix="stardroid-sim195-") as temporary:
        work = Path(temporary)
        def run(*args):
            return subprocess.run(args, cwd=root, capture_output=True, text=True)
        def check(*args):
            result = run(*args)
            if result.returncode:
                raise RuntimeError(f"{args[0]} failed\n{result.stdout}{result.stderr}")
            return result.stdout + result.stderr

        check(sys.executable, "tests/create_gameplay113.py", "--output-dir", work)
        check(sys.executable, "tests/create_ums_fixtures89.py", "--output-dir", work)
        check(sys.executable, "tests/create_simulation195.py", work)
        common = [cxx,"-std=c++17","-O0","-g0","-w","-pthread","-DOPENBW_ENABLE_UI","-DOPENBW_NO_SDL_IMAGE",
                  "-DOPENBW_NO_SDL_MIXER","-Itests","-Inative","-Inative-engine","-Inative-engine/ui","-Inative-engine/web"]
        check("cc","-O0","-c","vendor/libsmacker/smacker.c","-o",work/"smacker.o")
        check(*common,"-c","native/generated/wasm_backend.cpp","-o",work/"backend.o")
        flat=work/"gameplay113-stopped.scx"
        for name,maps in [
            ("native_simulation195",[flat,work/"selectors-cloak.scx"]),
            ("native_original_ai195",[flat]),
            ("native_team_trigger195",[work/"ums89-settings-human-only.scx"])
        ]:
            check(*common,f"tests/{name}.cpp",work/"smacker.o",work/"backend.o","-o",work/name)
            logs=check(work/name,core,*maps).splitlines()
            runs.append({"test":name,"output":logs})
            print(f"{name}: {sum(line.startswith('PASS') for line in logs)} passed", flush=True)
    if options.output:
        options.output.write_text(json.dumps({"version":"1.9.15","passed":True,"runs":runs},indent=2)+"\n")


if __name__=="__main__":
    main()
