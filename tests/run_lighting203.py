#!/usr/bin/env python3
"""Compare the workbook-pinned SC4J-SCR shader and exercise both StarDroid compositors."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import textwrap

ROOT = Path(__file__).resolve().parents[1]
PIN = "49b5d9ce539f5eeda80ba8d5a217a2200bdcb464"
REFERENCE = "scr-render/src/main/java/org/fogofwarlabs/sc4j/scr/render/hd/"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", required=True, type=Path, help="SC4J-SCR git checkout containing the workbook commit")
    parser.add_argument("--include", required=True, type=Path, help="host-compatible EGL, GLES2, GLES3 and KHR header root")
    parser.add_argument("--assets", required=True, type=Path, help="imported HD2 pack directory")
    parser.add_argument("--work", required=True, type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    work = args.work.resolve()
    work.mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, LIBGL_ALWAYS_SOFTWARE="1")
    sources = {}
    for name in ["HdSceneRenderer.java", "HdLighting.java"]:
        sources[name] = subprocess.check_output(["git", "-C", args.oracle, "show", f"{PIN}:{REFERENCE}{name}"])
    scene = sources["HdSceneRenderer.java"].decode()
    assert re.search(r"LIGHT_INTENSITY_DIVISOR\s*=\s*100\.0f", scene)
    assert "lights.getIntensity(imageIndex, frameIndex) / LIGHT_INTENSITY_DIVISOR" in scene
    match = re.search(r'\bBLIT_SHADER\s*=\s*"""\n(.*?)""";', sources["HdLighting.java"].decode(), re.S)
    fragment = textwrap.dedent(match[1]).strip() + "\n"
    shader = work / "reference.frag"
    shader.write_text(fragment)
    suites = [
        ("reference", "native_lighting203.cpp", [shader]),
        ("authored", "native_compositing203.cpp", [args.assets.resolve()]),
        ("synthetic", "native_normal197_materials.cpp", [work / "blank-bright-fixtures", "candidate"]),
        ("effects", "native_normal195_effects.cpp", []),
    ]
    results = {}
    for name, unit, parameters in suites:
        command = ["g++", "-std=c++17", "-O2", "-pthread", "-DUSE_OZONE", "-I"+str(args.include.resolve()),
                   ROOT / "tests" / unit]
        if name != "reference":
            command.append(ROOT / "native/gpu_renderer.cpp")
        binary = work / name
        command.extend(["-l:libGL.so.1", "-l:libEGL.so.1", "-o", binary])
        subprocess.run(command, check=True)
        log = subprocess.run([binary, *parameters], env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        (work / (name+".log")).write_text(log.stdout)
        if log.returncode:
            raise RuntimeError(f"{name} failed: {log.stdout[-3000:]}")
        result = next(json.loads(line.removeprefix("RESULT ")) for line in log.stdout.splitlines() if line.startswith("RESULT "))
        assert result["passed"], name
        print(name, result, flush=True)
        results[name] = result
    report = {
        "passed": True, "build": 203, "item": 94, "referenceCommit": PIN,
        "referenceSourceSha256": {name:sha(data) for name,data in sources.items()},
        "referenceShaderSha256": sha(fragment.encode()),
        "referenceCases": ["directional", "oblique normal with specular", "mirrored normal", "emission with zero AO",
                           "point light with nonzero depth", "same point with zero depth", "overlapping colored lights",
                           "specular response under overlapping colored lights", "unlit base under colored emitters"],
        "cellChecks": ["circle misses diagonal cell", "edge emitter admitted despite eight disjoint squares",
                       "stronger corner emitter in full cell", "offscreen emitters do not exhaust global slots"],
        "assetSha256": {p.name:sha(p.read_bytes()) for p in sorted(args.assets.glob("*.anim"))},
        "renderer": next(line.removeprefix("Reference renderer: ") for line in (work/"reference.log").read_text().splitlines()
                         if line.startswith("Reference renderer: ")),
        "results": results, "physicalAndroidGpu": False,
        "limits": ["Reference comparison covers the opaque desktop deferred lighting pass before postprocessing.",
                   "Imported translucent sprite overlaps, clipping, and effects are tested between the production CPU and GLES compositors.",
                   "Mobile retains at most eight lights per cell. The reference can accumulate more. The optional coarse light-field mode is approximate.",
                   "Mesa runs validate pixels, not phone GPU performance."],
    }
    if args.report:
        args.report.write_text(json.dumps(report, indent=2)+"\n")


if __name__ == "__main__":
    main()
