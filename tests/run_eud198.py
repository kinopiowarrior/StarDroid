#!/usr/bin/env python3
"""Compile the prepared native game and run the build 198 virtual-memory fixtures."""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
PIN = "49b5d9ce539f5eeda80ba8d5a217a2200bdcb464"
REF = f"https://github.com/fogofwarlabs/sc4j-scr/blob/{PIN}/scr-game/src/test/java/org/fogofwarlabs/sc4j/scr/game/trigger/eud/"
FLAGS = ["-std=c++17", "-O0", "-g0", "-w", "-pthread", "-DOPENBW_ENABLE_UI", "-DOPENBW_NO_SDL_IMAGE",
         "-DOPENBW_NO_SDL_MIXER", "-I.", "-Itests", "-Inative", "-Inative-engine", "-Inative-engine/ui", "-Inative-engine/web"]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", type=Path, required=True, help="Original Classic game MPQ directory")
    parser.add_argument("--cxx", default=os.environ.get("CXX"), help="Host C++17 compiler or wrapper")
    parser.add_argument("--output", type=Path, help="Save the JSON receipt")
    args = parser.parse_args()
    core = args.core.resolve()
    for name in ("StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq"):
        if not (core/name).is_file():
            parser.error(f"Missing original game data {name}")
    ndk = ROOT/".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
    if args.cxx:
        compiler = [args.cxx]
    elif ndk.exists() and sys.platform.startswith("linux"):
        compiler = [str(ndk), "--target=x86_64-unknown-linux-gnu", "--gcc-toolchain=/usr"]
    else:
        compiler = [shutil.which("c++") or "c++"]

    def run(command):
        result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f"{command[0]} failed\n{result.stdout}{result.stderr}")
        return result.stdout + result.stderr

    groups = {n: [] for n in (62, 63, 68, 70, 71, 72)}
    with tempfile.TemporaryDirectory(prefix="stardroid-eud198-") as temporary:
        work = Path(temporary)
        maps = work/"maps"
        for generator, dest in [("requirements95", maps), ("pools95", maps), ("mouse105", maps/"mouse")]:
            run([sys.executable, f"tests/create_eud_{generator}.py", "--output-dir", dest])
        requirement = maps/"eud95-requirements.scx"
        mouse = maps/"mouse/eud105-mouse-authored.scx"
        pools = maps/"eud95-pools.scx"
        legacy_pools = maps/"eud95-pools-legacy.scx"
        hashes = {p.name: digest(p) for p in (requirement, mouse, pools, legacy_pools)}
        run(["cc", "-O0", "-c", "vendor/libsmacker/smacker.c", "-o", work/"smacker.o"])
        run([*compiler, *FLAGS, "-c", "native/generated/wasm_backend.cpp", "-o", work/"backend.o"])
        def probe(stem, *fixtures):
            print(f"Compiling {stem}", flush=True)
            run([*compiler, *FLAGS, f"tests/{stem}.cpp", work/"backend.o", work/"smacker.o", "-o", work/stem])
            output = run([work/stem, core, *fixtures])
            print(output, end="", flush=True)
            return output
        current = probe("native_eud198", requirement, mouse)
        for line in current.splitlines():
            if line.startswith("PASS "):
                _, number, name = line.split(" ", 2)
                groups[int(number)].append(name)
        if not all(groups.values()) or "different local viewpoints produce identical ordered input hashes" not in groups[62]:
            raise RuntimeError("Missing EUD test group or recording")
        pool = probe("native_eud_pools95", pools, legacy_pools)
        end = next(line for line in pool.splitlines() if line.startswith("PASS EUD95 pools; checks="))
        pool_checks = int(end.split("=")[-1])

    reference = {62: ["region/LocalViewTest.java"], 63: ["EudCurrentPlayerTest.java", "EudGameContextWritesTest.java", "EudLiveEffectsTest.java"],
                 68: ["ClassicButtonSetsTest.java", "EudOrderRequirementBuildTest.java", "EudWallMapTest.java"],
                 70: ["unit/ClassicUnitMemoryGameTest.java", "unit/ClassicSpriteTableRegionTest.java"],
                 71: ["EudPoolHeadsTest.java"], 72: ["EudStormArchivesTest.java"]}
    report = {
        "version": "1.9.17", "build": 198, "passed": True, "host": "native C++17, original Classic game data",
        "checks": sum(len(names) for names in groups.values()), "cases": groups, "fullSizePoolChecks": pool_checks,
        "historicalPoolWorkload": [line[5:] for line in pool.splitlines() if line.startswith("PASS ")],
        "fixtureSHA256": hashes,
        "inputReplay": "48 frames per local viewpoint, matched against network simulation at each frame",
        "baseline": ["Frame writes previously stayed in a read-only shadow and a forward jump could strand the command cursor.",
                     "Expansion was a read-only boolean. Start-location writes were absent.",
                     "Live sprite type changes were rejected. The original order pool used a synthetic table base.",
                     "A head-only STR chain did not install. Warp-in of a stock Terran depot could wait forever after construction reached zero.",
                     "Map archive sector-size and header-offset fields were missing."],
        "reference": {k: [REF+name for name in names] for k, names in reference.items()},
        "limits": [
            "Original Wall and block a million zerglings 3 and eud_com.scx files were unavailable. The authored maps exercise the same construction and archive field paths with caller-supplied game data.",
            "Archive nodes use portable virtual addresses for the three opened game archives and the map. The appendix's four embedded PC installation archives have a different address layout.",
            "A single small head-only install is verified for sprite and order pools. All four historical full-size replacements retain their mapped layouts. Replacing a second valid chain in the same pool and direct writes that arbitrarily rewire individual native free-list links are unsupported.",
            "Game frame writes accept nonnegative signed-safe counters. Written start locations must lie inside the loaded map.",
            "The 0.1.8 registry for plugin-provided memory regions leaves the two built-in local-view and archive test fixtures unchanged.",
            "The receipt covers the listed host engine fixtures. Physical Android testing is separate."
        ],
        "sourceSHA256": {name: digest(ROOT/name) for name in (
            "patches/native-eud-context198.patch", "tests/native_eud198.cpp", "tests/native_eud_pools95.cpp")}
    }
    print(f"{report['checks']} build 198 scenarios and {pool_checks} retained pool checks passed")
    if args.output:
        args.output.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
