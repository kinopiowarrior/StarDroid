"""Benchmark the production GLES renderer with locally owned Marine and Firebat graphics.

The --baseline argument is an optional older checkout containing native/gpu_renderer.cpp.
Do not include an HD pack or extracted MPQ art in the published source or report.
"""
import argparse
import json
import os
from pathlib import Path
import re
import statistics
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SPRITES = {226: "firebat.grp", 227: "tfbShad.grp", 239: "marine.grp", 240: "tmaShad.grp"}


def decode_grp(data):
    frames, width, height = struct.unpack_from("<3H", data)
    if frames < 8:
        raise ValueError("Original GRP has fewer than eight frames")
    output = bytearray()
    for frame in range(8):
        x, y, w, h, top = struct.unpack_from("<4BI", data, 6 + frame * 8)
        pixels = bytearray(2 * w * h)
        for row in range(h):
            pos = top + struct.unpack_from("<H", data, top + 2 * row)[0]
            column = 0
            while column < w:
                command = data[pos]
                pos += 1
                count = command & (127 if command & 128 else 63)
                if not count or column + count > w:
                    raise ValueError("Invalid GRP row")
                if command & 128:
                    column += count
                    continue
                if command & 64:
                    values = bytes([data[pos]]) * count
                    pos += 1
                else:
                    values = data[pos:pos+count]
                    pos += count
                for value in values:
                    at = (row * w + column) * 2
                    pixels[at:at+2] = bytes([value, 255])
                    column += 1
        output += struct.pack("<4i", x-width//2, y-height//2, w, h) + pixels
    return output


def prepare_art(mpq_dir, work):
    archives = {p.name.lower(): p for p in mpq_dir.iterdir()}
    tool = work / "mpq-member"
    cxx = os.environ.get("CXX", "c++")
    subprocess.run([cxx, "-std=c++17", "-O2", "-I", ROOT / "native-engine",
                    ROOT / "tests/native_mission_extract.cpp", "-o", tool], check=True)
    for image, name in SPRITES.items():
        tmp = work / "original.grp"
        subprocess.run([tool, archives["stardat.mpq"], "unit/terran/"+name, tmp], check=True)
        (work / f"{image}.mask").write_bytes(decode_grp(tmp.read_bytes()))
    subprocess.run([tool, archives["broodat.mpq"], "tileset/twilight.wpe", work / "twilight.wpe"], check=True)


def build(tree, work, name, include):
    binary = work / name
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O2", "-g0", "-pthread",
                    "-DUSE_OZONE", "-I", include, "-I", tree / "native", "-I", ROOT / "tests",
                    ROOT / "tests/native_gpu_crowd210.cpp", tree / "native/gpu_renderer.cpp",
                    "-l:libGL.so.1", "-l:libEGL.so.1", "-o", binary], check=True)
    return binary


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--mpq-dir", type=Path, required=True)
    p.add_argument("--pack", type=Path, required=True)
    p.add_argument("--gles-include", type=Path, required=True)
    p.add_argument("--baseline", type=Path)
    p.add_argument("--report", type=Path, required=True)
    args = p.parse_args()
    records = {}
    with tempfile.TemporaryDirectory(prefix="crowded-battle-") as temporary:
        work = Path(temporary)
        prepare_art(args.mpq_dir, work)
        current = build(ROOT, work, "current", args.gles_include)
        programs = {"current": current, "fallback": current}
        if args.baseline:
            programs["previous"] = build(args.baseline, work, "previous", args.gles_include)
        modes = list(programs)
        for trial in range(3):
            for mode in modes[trial % len(modes):] + modes[:trial % len(modes)]:
                env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE="1", LP_NUM_THREADS="2")
                if mode == "fallback":
                    env["MESA_EXTENSION_OVERRIDE"] = "-GL_EXT_shader_framebuffer_fetch"
                out = subprocess.check_output([programs[mode], args.pack, work, work / "twilight.wpe"],
                                              text=True, env=env)
                for line in out.splitlines():
                    match = re.match(r"^(Classic|HD) (\d+) (.*)$", line)
                    if match:
                        row = dict(item.split("=") for item in match[3].split())
                        case = f"{match[1]} {match[2]}"
                        records.setdefault(case, {}).setdefault(mode, []).append(row)
    expected_cases = {f"{style} {count}" for style in ("Classic", "HD") for count in (16, 128, 320)}
    if set(records) != expected_cases:
        raise AssertionError(f"Incomplete scene coverage: {sorted(records)}")
    summary = {}
    for case, modes in records.items():
        if set(modes) != set(programs) or any(len(runs) != 3 for runs in modes.values()):
            raise AssertionError(f"Incomplete modes or trials for {case}")
        hashes = {row["hash"] for runs in modes.values() for row in runs}
        if len(hashes) != 1:
            raise AssertionError(f"{case} produced different frames")
        summary[case] = {mode: statistics.median(float(row["median"]) for row in runs)
                         for mode, runs in modes.items()}
    args.report.write_text(json.dumps({"medianCompletedFrameMs": summary, "records": records}, indent=2)+"\n")
    print(json.dumps(summary, indent=2))


if __name__ == "__main__":
    main()
