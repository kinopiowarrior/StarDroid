#!/usr/bin/env python3
"""Run the legacy authored-map, ordinary unit and spectator cases against the current engine."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
import json
import os
from pathlib import Path
import shlex
import struct
import subprocess
import sys

from create_eud_replay100 import scenario100
from create_eud_save95 import memory
from create_ums_fixtures89 import chunk, condition, mpq, trigger, unit

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / "tests"
BUILDINGS = [106,109,110,111,112,113,114,116,122,123,131,132,133,134,135,136,137,138,139,
             140,141,142,143,144,146,149,154,155,156,157,159,160,162,163,164,165,166,167,169,170,171,172]


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def building_fixture(path):
    raw = scenario100()
    sections = {}
    offset = 0
    while offset < len(raw):
        tag, length = struct.unpack_from("<4sI", raw, offset)
        sections[tag.decode("ascii")] = raw[offset+8:offset+8+length]
        offset += 8 + length
    rows = 0x191943c8 + len(sections["STR "]) - 1024
    sections["UNIT"] += b"".join(unit(kind, 0, ((i % 7) + 1) * 236, ((i // 7) + 1) * 250, 100+i)
                                for i, kind in enumerate(BUILDINGS))
    sections["UNIT"] += unit(113, 6, 1800, 1750, 200)  # Opponent-owned Factory for inspection.
    # Each structure points to the same three authored replay callbacks in positions 7, 8 and 9.
    for start in range(0, len(BUILDINGS), 20):
        writes = []
        for kind in BUILDINGS[start:start+20]:
            entry = 0x5187e8 + 12 * kind
            writes.extend([memory(entry, 3), memory(entry+4, rows)])
        sections["TRIG"] += trigger([condition(22)], writes)
    path.write_bytes(mpq(b"".join(chunk(tag, data) for tag, data in sections.items())))


def shared_cases(work):
    # These archived standalone drivers each include the entire runtime. Combine only the
    # applicable case bodies, keeping their original assertions while compiling the engine once.
    def body(name):
        return (TESTS / name).read_text()
    ums = body("native_ums_buttons111.cpp")
    replay = body("native_eud_replay100.cpp")
    observer = body("native_observer159.cpp")
    (work / "ums_cases.cpp").write_text(
        '#define main retainedIntegration89\n#include "native_ums_integration89.cpp"\n#undef main\n' +
        ums[ums.index("static int select111"):].replace("int main(", "int umsCases(", 1))
    camera = body("native_eud_camera95.cpp")
    checks = camera[camera.index("static int checks95="):camera.index("static void load95")]
    (work / "replay_cases.cpp").write_text(
        checks + replay[replay.index("static void controls100()"):].replace("int main(", "int replayCases(", 1))
    (work / "observer_cases.cpp").write_text(
        observer[observer.index("static std::string maps159;"):observer.index("static void view_save159()")] +
        observer[observer.index("static void replay159()"):observer.index("static void closed_seat159()")])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True, help="Core MPQs")
    parser.add_argument("--include", type=Path, action="append", default=[], help="Host GLES/EGL or Asio headers")
    parser.add_argument("--work", type=Path, required=True)
    parser.add_argument("--report", type=Path, required=True)
    args = parser.parse_args()
    work, data = args.work.resolve(), args.data.resolve()
    work.mkdir(parents=True, exist_ok=True)
    fixtures = work / "fixtures"
    fixtures.mkdir(exist_ok=True)
    original_tests = ("native_ums_integration89.cpp", "native_ums_buttons111.cpp", "native_eud_camera95.cpp",
                      "native_eud_replay100.cpp", "native_observer159.cpp", "native_card_compatibility215.cpp",
                      "create_ums_buttons111.py", "create_observer159.py", "create_eud_replay100.py",
                      "create_eud_save95.py", "create_ums_fixtures89.py", "create_eud_vm95.py")
    shared_cases(work)
    subprocess.run([sys.executable, TESTS/"create_ums_buttons111.py", "--output-dir", fixtures], check=True)
    subprocess.run([sys.executable, TESTS/"create_observer159.py", fixtures], check=True)
    (fixtures / "replay.scx").write_bytes(mpq(scenario100()))
    building_fixture(fixtures / "buildings.scx")
    exe = work / "card-compatibility"
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    flags = ["-std=c++17","-O0","-g0","-pthread","-DOPENBW_ENABLE_UI","-DOPENBW_NO_SDL_IMAGE",
             "-DOPENBW_NO_SDL_MIXER","-DUSE_OZONE","-D__GBM__","-ffunction-sections","-fdata-sections"]
    include = ["-I"+str(d.resolve()) for d in (work, TESTS, ROOT/"native-engine",
               ROOT/"native-engine/ui", ROOT/"native-engine/web", *args.include)]
    runtime_sources = [path for directory in ("native", "native-engine", "vendor/libsmacker")
                       for path in (ROOT/directory).rglob("*") if path.suffix in (".h",".cpp",".c",".inc",".hpp")]
    tracked = sorted(set([*runtime_sources, *(TESTS/case for case in original_tests), Path(__file__).resolve()]))
    def source_hash():
        return sha256("".join(f"{p.relative_to(ROOT)} {digest(p)}\n" for p in tracked).encode()).hexdigest()
    before = source_hash()
    subprocess.run(["cc", "-O2", "-c", ROOT/"vendor/libsmacker/smacker.c", "-o", work/"smacker.o"], check=True)
    subprocess.run([*compiler, *flags, *include, TESTS/"native_card_compatibility215.cpp",
                    ROOT/"native/generated/wasm_backend.cpp", ROOT/"native/gpu_renderer.cpp", work/"smacker.o",
                    "-Wl,--gc-sections","-l:libGL.so.1","-l:libEGL.so.1","-o",exe], check=True)
    cases = {f"{mode}-input{enabled}":
             ["ums",data,fixtures/f"ums111-stockcards-{mode}.scx",int(mode=="authored"),enabled]
             for mode in ("ordinary","authored") for enabled in (0,1)}
    cases.update(replay=["replay",data,fixtures/"replay.scx"], observer=["observer",data,fixtures],
                 buildingOverrides=["buildings",data,fixtures/"buildings.scx"," ".join(map(str, BUILDINGS))])
    def run_case(case):
        name, argv = case
        result = subprocess.run([exe,*map(str,argv)], capture_output=True, text=True, cwd=work)
        (work/(name+".log")).write_text(result.stdout+result.stderr)
        if result.returncode: raise RuntimeError(name+" failed\n"+result.stdout+result.stderr)
        summary = result.stdout.strip().splitlines()[-1]
        print(name, summary, flush=True)
        return name, summary
    with ThreadPoolExecutor(max_workers=2) as pool:
        results = dict(pool.map(run_case, cases.items()))
    if before != source_hash():
        raise RuntimeError("Native sources changed while the integration checks were running")
    inputs = [data/n for n in ("StarDat.mpq","BrooDat.mpq","patch_rt.mpq")]
    report = {"passed":True, "sourceSha256":before, "binarySha256":digest(exe),
              "inputs":{p.name:digest(p) for p in [*inputs,*sorted(fixtures.glob("*.scx"))]},
              "legacyCaseOutput":results, "scope":"Native engine with original game MPQs and generated UMS maps. "
              "Legacy case names/numbers identify their original regression fixtures."}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2)+"\n")


if __name__ == "__main__":
    main()
