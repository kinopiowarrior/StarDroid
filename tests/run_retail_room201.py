#!/usr/bin/env python3
"""Check negotiated PC game slots, rendering palettes, turn timing, and world state on the stock four-seat map."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import zlib

ROOT = Path(__file__).resolve().parents[1]
EXPECTED = {
    "melee-sparse": (2, 64), "ffa-four": (4, 64), "tvb-four": (4, 64),
    "melee-twelve-tps": (2, 127), "melee-eight-tps": (2, 120),
}

def records(lines):
    result = {}
    for line in lines:
        if not line.startswith("DATA "):
            continue
        _, profile, turn, frame, *words = line.split()
        entry = (profile, int(turn))
        if profile not in EXPECTED or entry in result or len(words) != 4:
            raise ValueError(f"Invalid trace line {line}")
        result[entry] = [int(frame)] + [int(x, 16) for x in words]
    if len(result) != len(EXPECTED) * 64:
        raise ValueError("Incomplete room trace")
    return result

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for flag in ("core", "map", "work"):
        p.add_argument("--" + flag, type=Path, required=True)
    p.add_argument("--driver", type=Path, help="Previously compiled native_retail_room201 test driver")
    p.add_argument("--oracle-log", type=Path, help="Output of upstream RoomSimulationOracle201")
    args = p.parse_args()
    map_path = args.map.resolve()
    map_data = map_path.read_bytes()
    if len(map_data) != 77080 or (~zlib.crc32(map_data) & 0xffffffff) != 0x2676f27d:
        raise ValueError("The original four-seat Opposing City States '98 archive is required")
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    driver = args.driver.resolve() if args.driver else work / "native-retail-room201"
    if not args.driver:
        cxx = shlex.split(os.environ.get("CXX", "c++"))
        flags = ["-std=c++17", "-O1", "-pthread", "-DOPENBW_ENABLE_UI", "-DOPENBW_NO_SDL_IMAGE",
                 "-DOPENBW_NO_SDL_MIXER", "-Inative-engine", "-Inative-engine/ui", "-Inative-engine/web"]
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-O1", "-c", "vendor/libsmacker/smacker.c",
                        "-o", work / "smacker.o"], cwd=ROOT, check=True)
        subprocess.run([*cxx, *flags, "-c", "native/generated/wasm_backend.cpp", "-o", work / "backend.o"], cwd=ROOT, check=True)
        subprocess.run([*cxx, *flags, "tests/native_retail_room201.cpp", work / "backend.o", work / "smacker.o",
                        "-o", driver], cwd=ROOT, check=True)
    execution = subprocess.run([driver, args.core.resolve(), map_path], cwd=ROOT, text=True,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (work / "native.log").write_text(execution.stdout)
    execution.check_returncode()
    actual = records(execution.stdout.splitlines())
    if args.oracle_log:
        expected = records(args.oracle_log.read_text().splitlines())
        for key, values in expected.items():
            if values != actual[key]:
                raise ValueError(f"{key}: native {actual[key]} versus upstream {values}")
    report = {
        "map_sha256": hashlib.sha256(map_data).hexdigest(),
        "profiles": {},
        "upstream_compared": bool(args.oracle_log),
    }
    for name, (views, frames) in EXPECTED.items():
        checkpoints = [actual[name, turn] for turn in range(64)]
        binary = b"".join(n.to_bytes(4, "little") for row in checkpoints for n in row)
        report["profiles"][name] = {
            "local_views": views, "turns_per_view": 64, "final_frame": frames,
            "checkpoints_sha256": hashlib.sha256(binary).hexdigest(),
        }
    (work / "result.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))

if __name__ == "__main__":
    main()
