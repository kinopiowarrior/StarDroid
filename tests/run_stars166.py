#!/usr/bin/env python3
"""Revalidate production star geometry for the automatic optimization release.

The immutable build162 harness exercises the same production Terrain code with
its SceneSink recorder. Automatic policy and actual GLES raster/fallback tests
are separate: see run_render_defaults166.py and render-defaults166.json.
"""
from pathlib import Path
import argparse
import fcntl
import hashlib
import importlib.util
import json
import os
import shlex
import struct
import subprocess
import zipfile


ROOT = Path(__file__).resolve().parents[1]
BASELINE_SHA256 = "1fe62fc7e1fcbf7d9fa071c3e64452a06d6a5231780305cb4eb77f575acb763d"
BASELINE_PREFIX = "StarDroid-1.8.23/"


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path,
                        default=ROOT.parent / "deliverables165/StarDroid-1.8.23-source.zip")
    args = parser.parse_args()
    if sha(args.baseline) != BASELINE_SHA256:
        raise RuntimeError("Baseline ZIP does not match the delivered build165 source")

    out = ROOT / "build-native/stars166"
    out.mkdir(parents=True, exist_ok=True)
    recipe = ROOT / "tests/run_zoom_diagnosis157.py"
    source = ROOT / "tests/native_stars162.cpp"
    patch = ROOT / "patches/native-stars162.patch"
    spec = importlib.util.spec_from_file_location("fixture_stars166", recipe)
    fixture = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fixture)
    pack = out / "synthetic"
    fixture.fixtures(pack)
    (pack / "hd2/tileset/platform.dds.vr4").write_bytes(fixture.grp([
        (64, fixture.dds(64, 0, 0)),
        (64, fixture.dds(64, 255, 0x3186)),
        (64, fixture.dds(64, 128, 0x764f)),
    ]))
    dense = out / "dense"
    fixture.fixtures(dense)
    headers = b"".join(struct.pack("<IHH", 4000, 64, 64) for _ in range(5))
    stars = struct.pack("<6H", 0, 0, 0, 0, 8, 8) * 20000
    (dense / "hd2/parallax/star.spk").write_bytes(struct.pack("<II", 5, 48) + headers + stars)

    exe = out / "stars166"
    flags = ["-std=c++17", "-O2", "-g0", "-pthread"]
    cxx = os.environ.get("CXX", "g++")
    deps = {Path(__file__).resolve(), source, recipe, patch}
    with open("/tmp/stardroid-compile166.lock", "a") as lock:
        fcntl.flock(lock.fileno(), fcntl.LOCK_EX)
        raw = subprocess.check_output(
            [cxx, *flags, "-MM", "-MT", "deps", str(source)], text=True, cwd=ROOT)
        for line in raw.replace("\\\n", " ").splitlines():
            for name in shlex.split(line.partition(":")[2]):
                deps.add((ROOT / name).resolve())

        def binding():
            return {str(p.relative_to(ROOT)): sha(p) for p in sorted(deps)
                    if p.is_relative_to(ROOT)}

        before = binding()
        baseline_compared = {}
        # This suite intentionally reuses the delivered harness and unchanged
        # production geometry; the renderer's new automatic policy has its own
        # real-GLES suite. Refuse to silently move the geometry baseline.
        with zipfile.ZipFile(args.baseline) as archive:
            for relative, digest in before.items():
                if relative == "tests/run_stars166.py":
                    continue
                baseline_digest = hashlib.sha256(archive.read(BASELINE_PREFIX + relative)).hexdigest()
                if digest != baseline_digest:
                    raise RuntimeError("Star geometry dependency differs from delivered build165: " + relative)
                baseline_compared[relative] = baseline_digest

        build_command = [cxx, *flags, str(source), "-o", str(exe)]
        build = subprocess.run(build_command, capture_output=True, text=True, cwd=ROOT)
        (out / "compile.log").write_text(build.stdout + build.stderr)
        if build.returncode:
            raise RuntimeError(build.stderr[-5000:])
        run = subprocess.run([str(exe), str(pack), str(dense)], capture_output=True,
                             text=True, timeout=120, cwd=ROOT)
        (out / "run.log").write_text(run.stdout + run.stderr)
        if run.returncode:
            raise RuntimeError(run.stdout[-2000:] + run.stderr[-4000:])
        results = [line[7:] for line in run.stdout.splitlines() if line.startswith("RESULT ")]
        if len(results) != 1:
            raise RuntimeError("Expected exactly one native test result")
        result = json.loads(results[0])
        if not result["passed"] or result["checks"] != 117367 or result["cameras"] != 4:
            raise RuntimeError("Incomplete star geometry/order/culling coverage")
        if before != binding():
            raise RuntimeError("Sources changed during star validation")

    report = {
        "build": 166,
        "passed": True,
        "baselineSourceSha256": BASELINE_SHA256,
        "baselineComparedSha256": baseline_compared,
        "sourceStableDuringRun": True,
        "sourceSha256": before,
        "compiler": subprocess.check_output([cxx, "--version"], text=True).splitlines()[0],
        "compileFlags": flags,
        "executableSha256": sha(exe),
        "compileLogSha256": sha(out / "compile.log"),
        "logSha256": sha(out / "run.log"),
        "syntheticInputSha256": {str(p.relative_to(out)): sha(p)
                                  for directory in (pack, dense)
                                  for p in sorted(directory.rglob("*")) if p.is_file()},
        "result": result,
        "coverage": {
            "productionDependenciesUnchangedFrom165": True,
            "fullFootprintCullingMatchesIndependentPerSampleOracle": True,
            "negativeAndSubtileCamerasCovered": True,
            "acceptedBatchDestinationGeometryAndLayerOrderPreserved": True,
            "declinedBatchCropFallbackPreserved": True,
            "sourceCropsWithinAtlas": True,
            "currentFrameFullOpacityRequiredForCulling": True,
            "translucentTerrainDoesNotCullStars": True,
            "frameChangeClearsOcclusion": True,
            "denseBatchStagingBoundedTo4096": True,
            "denseBatchAuthoredOrderPreserved": True,
            "emptyTerrainSkippedOnlyOnOptimizedPath": True,
            "partialTerrainRetained": True,
            "missingTerrainArtFallbackPreserved": True,
        },
        "limits": [
            "Current production Terrain and StarOcclusion code compiled against the unchanged delivered host harness; SceneSink recorder, not a GPU raster test.",
            "Automatic renderer policy, real GLES output, and GPU failure recovery are validated separately in render-defaults166.json.",
            "Synthetic DDS/SPK fixtures, not original HD art; no phone FPS claim.",
            "Geometry equality compares destination crops and GPU layer identity in authored order; source crop bounds are independently checked.",
            "Only current-frame fully opaque terrain is culled; black fog is not assumed to be an opaque overwrite.",
        ],
    }
    (ROOT / "validation/stars166.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(result))


if __name__ == "__main__":
    main()
