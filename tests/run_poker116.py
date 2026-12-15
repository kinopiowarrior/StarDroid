#!/usr/bin/env python3
"""Diagnose the unchanged Poker slot trap; a completed assessment is not a fix."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import datetime
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time


ROOT = Path(__file__).resolve().parents[1]
MAP_SHA = "15b3cf630f6aff4706d644dd39e89876d8b353d837c7579cfcf05c090fff9f37"
CASES = (
    ("modern-auto-early", 2, "auto", 600, 2400),
    ("modern-auto-late", 2, "auto", 4000, 9000),
    ("modern-manual", 2, "manual", 600, 2400),
    ("classic-manual", 1, "manual", 600, 2400),
    ("expanded-wireframe-manual", 2, "manual64", 600, 2400),
    ("onehuman-network", 2, "network", 600, 2400),
    ("seeded-isolation", 2, "seed", 600, 2400),
)
RESULT_FIELDS = {
    "diagnosticsPassed", "slotResolved", "mapGameplayAccepted",
    "seededDiagnostic", "diagnosticDownstreamCompleted", "frames", "timingProfile", "network", "manualButtons",
    "expandedWireframes",
    "peakScarabs", "entered", "peakReels", "peakPoolUnits", "peakDisplayCards",
    "payoutText", "tokenAlive", "tokenX", "tokenY", "blackTileVerified",
    "fogVerified", "recoveredOperations",
}


def sha(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sources():
    # Include the complete engine/native/vendor trees, not a suffix-selected subset.
    files = {
        path
        for directory in ("native-engine", "native", "vendor")
        for path in (ROOT / directory).rglob("*")
        if path.is_file()
    }
    files.update((
        Path(__file__).resolve(),
        ROOT / "tests/native_poker116.cpp",
        ROOT / "tests/native_ums_integration89.cpp",
        ROOT / "tests/eud_poker110_sources.json",
    ))
    return {str(path.relative_to(ROOT)): sha(path) for path in sorted(files)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--map", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "build-native/poker116")
    parser.add_argument("--report", type=Path, default=ROOT / "validation/poker116.json")
    parser.add_argument("--compile-lock", type=Path, required=True)
    parser.add_argument("--skip-build", action="store_true")
    parser.add_argument("--build-only", action="store_true")
    args = parser.parse_args()
    if sha(args.map) != MAP_SHA:
        parser.error("Original Poker map SHA-256 does not match; refusing modified map")

    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    args.compile_lock.parent.mkdir(parents=True, exist_ok=True)
    before = sources()
    inputs = {
        str(args.map.resolve()): MAP_SHA,
        **{str((args.data / name).resolve()): sha(args.data / name)
           for name in ("StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq")},
    }
    binary = output / "native-poker116"
    receipt = output / "binary-sources.json"
    steps = []
    errors = []

    def run(name, command, timeout=1800):
        work = output / name
        work.mkdir(exist_ok=True)
        # A rerun must never attribute an old capture to the current binary.
        for capture in work.glob("*.ppm"):
            capture.unlink()
        log = work / "run.log"
        start = time.monotonic()
        with log.open("w") as stream:
            try:
                code = subprocess.run(
                    list(map(str, command)), cwd=work, env=os.environ.copy(),
                    stdout=stream, stderr=subprocess.STDOUT, timeout=timeout,
                ).returncode
            except subprocess.TimeoutExpired:
                code = -1
                stream.write("\nTIMEOUT\n")
            except OSError as error:
                code = -2
                stream.write(f"\nEXECUTION ERROR: {error}\n")
        results = []
        parse_errors = []
        for line in log.read_text(errors="replace").splitlines():
            if line.startswith("RESULT "):
                try:
                    result = json.loads(line[7:])
                    if not isinstance(result, dict):
                        raise ValueError("RESULT must be an object")
                    results.append(result)
                except (ValueError, json.JSONDecodeError) as error:
                    parse_errors.append(str(error))
        row = {
            "name": name, "command": list(map(str, command)), "exitCode": code,
            "seconds": round(time.monotonic() - start, 2),
            "summary": results[-1] if results else {}, "resultCount": len(results),
            "resultParseErrors": parse_errors, "log": str(log), "logSha256": sha(log),
            "captures": [{"path": str(path), "sha256": sha(path)}
                         for path in sorted(work.glob("*.ppm"))],
        }
        print(name, code, flush=True)
        if code:
            print(log.read_text(errors="replace")[-2500:], flush=True)
        return row

    built = False
    if args.skip_build:
        try:
            old = json.loads(receipt.read_text())
            built = old["sources"] == before and old["binary"] == sha(binary)
            if not built:
                errors.append("Stale Poker binary or source receipt")
        except (OSError, ValueError, KeyError) as error:
            errors.append(f"Cannot verify existing binary: {error}")
    else:
        steps.append(run("compile-smacker", [
            "flock", args.compile_lock.resolve(), "gcc", "-O2", "-c",
            ROOT / "vendor/libsmacker/smacker.c", "-o", output / "smacker.o",
        ]))
        if steps[-1]["exitCode"] == 0:
            steps.append(run("compile-native", [
                "flock", args.compile_lock.resolve(), "g++", "-std=c++17", "-O1",
                "-g0", "-rdynamic", "-pthread", "-DOPENBW_ENABLE_UI",
                "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER",
                *["-I" + str(ROOT / "native-engine" / directory)
                  for directory in ("", "ui", "web")],
                ROOT / "tests/native_poker116.cpp",
                ROOT / "native/generated/wasm_backend.cpp", output / "smacker.o",
                "-o", binary,
            ], 3600))
        built = len(steps) == 2 and all(row["exitCode"] == 0 for row in steps)
        built = built and before == sources() and binary.is_file()
        if built:
            receipt.write_text(json.dumps({"sources": before, "binary": sha(binary)}, indent=2) + "\n")

    runs = []
    if built and not args.build_only:
        def context(case):
            name, timing, mode, purchase, frames = case
            row = run(name, [binary, args.data.resolve(), args.map.resolve(),
                             timing, mode, purchase, frames])
            row.update(timingProfile=timing, mode=mode, purchaseFrame=purchase,
                       requestedFrames=frames, diagnosticOnly=mode == "seed")
            summary = row["summary"]
            problems = []
            missing = sorted(RESULT_FIELDS - summary.keys())
            if missing:
                problems.append("Missing RESULT fields: " + ", ".join(missing))
            if row["resultCount"] != 1 or row["resultParseErrors"]:
                problems.append("Expected exactly one valid RESULT object")
            for field in ("diagnosticsPassed", "slotResolved", "mapGameplayAccepted", "seededDiagnostic", "diagnosticDownstreamCompleted"):
                if type(summary.get(field)) is not bool:
                    problems.append(f"RESULT {field} must be boolean")
            if summary.get("seededDiagnostic") is not (mode == "seed"):
                problems.append("RESULT seededDiagnostic does not match run mode")
            if summary.get("timingProfile") != timing or summary.get("frames") != frames:
                problems.append("RESULT timing profile or frame count does not match request")
            if summary.get("expandedWireframes") is not (mode == "manual64"):
                problems.append("RESULT expandedWireframes does not match run mode")
            if mode == "seed" and (summary.get("slotResolved") is True or summary.get("mapGameplayAccepted") is True):
                problems.append("Seeded isolation must not claim original-map gameplay acceptance or resolution")
            if mode == "seed" and summary.get("diagnosticDownstreamCompleted") is not True:
                problems.append("Seeded isolation did not complete the downstream diagnostic")
            row["assessmentErrors"] = problems
            return row

        with ThreadPoolExecutor(max_workers=2) as pool:
            runs = list(pool.map(context, CASES))

    after = sources()
    inputs_after = {path: sha(path) if Path(path).is_file() else None for path in inputs}
    stable = before == after
    unchanged = inputs == inputs_after
    complete = (
        built and not args.build_only and stable and unchanged
        and len(runs) == len(CASES)
        and all(row["resultCount"] == 1 and not row["assessmentErrors"] for row in runs)
    )
    diagnostics_passed = complete and all(
        row["exitCode"] == 0 and row["summary"].get("diagnosticsPassed") is True
        for row in runs
    )
    original_runs = [row for row in runs if not row["diagnosticOnly"]]
    slot_resolved = (
        complete and len(original_runs) == 6
        and all(row["summary"].get("slotResolved") is True for row in original_runs)
    )
    report = {
        "build": 116, "assessmentOnly": True,
        "diagnosticChecksPassed": diagnostics_passed,
        "assessmentComplete": complete, "slotResolved": slot_resolved,
        "slotMachineOperational": slot_resolved,
        "passed": slot_resolved and diagnostics_passed,
        "status": "resolved" if slot_resolved else "unresolved",
        "createdUtc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "buildOnly": args.build_only, "buildSucceeded": built, "errors": errors,
        "sourceSha256": before, "sourceSha256After": after,
        "inputSha256": inputs, "inputSha256After": inputs_after,
        "binary": str(binary), "binarySha256": sha(binary) if binary.is_file() else None,
        "binarySourceReceipt": str(receipt),
        "binarySourceReceiptSha256": sha(receipt) if receipt.is_file() else None,
        "sourcesUnchangedDuringRun": stable, "originalInputsUnchangedDuringRun": unchanged,
        "steps": steps, "runs": runs, "mapCount": 1,
        "originalMapContexts": 6, "seededDiagnosticContexts": 1,
        "fullPlaythrough": False, "physicalDeviceTested": False,
        "productionPokerPatch": False, "mapModified": False,
        "limits": [
            "The original Poker slot trap remains unresolved unless all six unseeded contexts resolve.",
            "Seeded isolation changes in-memory unit state solely to diagnose downstream behavior; it cannot establish original-map resolution.",
            "A zero runner exit code means the diagnosis completed and invariant checks passed, not that Poker gameplay passed.",
            "The protected pool producer is unidentified; neither a map-authored fault nor a Windows-code issue is established.",
            "Host native evidence does not establish a full playthrough, physical Android input, or multi-phone radio behavior.",
        ],
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + "\n")
    return 0 if diagnostics_passed or (args.build_only and built and stable and unchanged) else 1


if __name__ == "__main__":
    raise SystemExit(main())
