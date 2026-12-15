#!/usr/bin/env python3
"""Run movement, path-search, AI and animation fixtures against the prepared native engine."""
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", required=True, type=Path, help="Directory with original Classic game MPQs")
    parser.add_argument("--cxx", default=os.environ.get("CXX"), help="Host C++17 compiler or wrapper")
    parser.add_argument("--output", type=Path, help="Write a JSON result")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    core = args.core.resolve()
    for name in ("StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq"):
        if not (core / name).is_file():
            parser.error(f"Missing game data: {name}")
    ndk = root / ".tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
    if args.cxx:
        cxx = [args.cxx]
    elif ndk.exists() and sys.platform.startswith("linux"):
        cxx = [str(ndk), "--target=x86_64-unknown-linux-gnu", "--gcc-toolchain=/usr"]
    elif shutil.which("c++"):
        cxx = ["c++"]
    else:
        parser.error("A host C++17 compiler is required")
    flags = ["-std=c++17", "-O0", "-g0", "-w", "-pthread", "-DOPENBW_ENABLE_UI",
             "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER", "-I.", "-Itests", "-Inative",
             "-Inative-engine", "-Inative-engine/ui", "-Inative-engine/web"]
    def run(command, **kwargs):
        return subprocess.run(command, cwd=root, check=True, **kwargs)
    with tempfile.TemporaryDirectory(prefix="stardroid-movement197-") as temporary:
        work = Path(temporary)
        run([sys.executable, "tests/create_gameplay113.py", "--output-dir", work], stdout=subprocess.DEVNULL)
        run(["cc", "-O0", "-c", "vendor/libsmacker/smacker.c", "-o", work/"smacker.o"])
        run([*cxx, *flags, "-c", "native/generated/wasm_backend.cpp", "-o", work/"backend.o"])
        run([*cxx, *flags, "tests/native_movement_scripts197.cpp", work/"smacker.o",
             work/"backend.o", "-o", work/"probe"])
        result = subprocess.run([work/"probe", core, work/"gameplay113-stopped.scx"], cwd=root,
                                capture_output=True, text=True)
        print(result.stdout, end="")
        if result.returncode:
            sys.stderr.write(result.stderr)
            result.check_returncode()
        path = run([sys.executable, "tests/local_path_visited197.py", *cxx], capture_output=True, text=True)
    checks = {item: [] for item in ("35", "36", "37", "51")}
    for line in result.stdout.splitlines():
        if line.startswith("PASS "):
            _, item, case = line.split(" ", 2)
            checks[item].append(case)
    if any(not cases for cases in checks.values()):
        raise RuntimeError("Missing native test group")
    reference = "https://github.com/fogofwarlabs/sc4j-scr/blob/49b5d9ce539f5eeda80ba8d5a217a2200bdcb464/scr-game/src/test/java/org/fogofwarlabs/sc4j/scr/game/"
    report = {
        "version": "1.9.16", "build": 197, "passed": True, "host": "native C++17",
        "gameData": ["StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq"],
        "fixture": "tests/create_gameplay113.py (gameplay113-stopped.scx), explicit production commands, authored script bytecode",
        "nativeChecks": sum(len(cases) for cases in checks.values()), "checksByItem": checks,
        "visitedBandCorpus": json.loads(path.stdout),
        "reference": {k: [reference + file for file in files] for k, files in {
            "35": ["movement/UnitGroupMovementTest.java", "movement/UnitSlidingTest.java"],
            "36": ["path/LocalPathSearchTest.java"], "37": ["ai/ComputerScriptsTest.java"],
            "51": ["sprite/script/IscriptWaitTest.java", "sprite/script/IscriptTransitionTest.java",
                   "sprite/script/IscriptOverlayTest.java"]}.items()},
        "baselineReproduction": ["wait 2 woke one tick early", "zero-chance random jump used another generator and excluded zero",
            "town-count jump treated inequality as a match", "unsupported opcode logged the following byte address",
            "compiled iscript WAIT 0 and WAITRAND 0 did not resume after unsigned-byte wrap",
            "START_AREATOWN reused an existing town and selected a nearby depot outside its trigger rectangle"],
        "scope": "Targeted host conformance cases. The local path digest covers all 1024 captured visited-band scenarios. AI opcode and animation coverage is enumerated above; the rest of the upstream suites and physical Android execution are outside this runner.",
        "sourceSHA256": {f: hashlib.sha256((root/f).read_bytes()).hexdigest() for f in
            ["patches/native-movement-scripts197.patch", "tests/native_movement_scripts197.cpp", "tests/local_path_visited197.py"]},
    }
    print(f"{report['nativeChecks']} native checks passed; visited-band SHA-256 {report['visitedBandCorpus']['sha256']}")
    if args.output:
        args.output.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
