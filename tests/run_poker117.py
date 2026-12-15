#!/usr/bin/env python3
"""Validate the separately repaired Poker map without claiming working slots."""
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
FIXED_SHA = "cbae48618f1091cc1fe2d46fbe38a0b68a574f7afe9e9ee3c62effcadd1bd3d5"
CASES = (
    ("original-trap", "original", 2, 0, 2400, False),
    ("safe-modern-repeat", "safe", 2, 0, 3600, True),
    ("safe-classic-repeat", "safe", 1, 0, 3600, True),
    ("safe-onehuman-network", "safe", 2, 1, 3600, True),
    ("safe-blocked-return", "blocked", 2, 0, 2400, True),
    ("safe-classic-blocked-return", "blocked", 1, 0, 2400, True),
    ("original-normal-play", "idle", 2, 0, 3600, False),
    ("safe-normal-play", "idle", 2, 0, 3600, True),
)


def sha(path):
    digest = hashlib.sha256()
    with Path(path).open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def sources():
    files = {path for directory in ("native-engine", "native", "vendor")
             for path in (ROOT / directory).rglob("*") if path.is_file()}
    files.update(ROOT / name for name in (
        "tests/run_poker117.py", "tests/native_poker117.cpp", "tests/native_ums_integration89.cpp",
        "tests/native_mission_extract.cpp", "scripts/repair_poker_slots117.py", "scripts/rebuild_mission_mpq.py",
        "scripts/poker_dcl117.py", "tests/poker117_archive_reads.json"))
    return {str(path.relative_to(ROOT)): sha(path) for path in sorted(files)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data", type=Path, required=True)
    parser.add_argument("--original", type=Path, required=True)
    parser.add_argument("--repaired", type=Path, required=True)
    parser.add_argument("--map-audit", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=ROOT / "build-native/poker117")
    parser.add_argument("--report", type=Path, default=ROOT / "validation/poker117.json")
    parser.add_argument("--compile-lock", type=Path, required=True)
    parser.add_argument("--skip-build", action="store_true")
    parser.add_argument("--build-only", action="store_true")
    args = parser.parse_args()
    if sha(args.original) != MAP_SHA or sha(args.repaired) != FIXED_SHA:
        parser.error("Map bytes do not match the audited original and six-byte safety repair")
    audit = json.loads(args.map_audit.read_text())
    if audit.get("originalMapSha256") != MAP_SHA or audit.get("repairedMapSha256") != FIXED_SHA or len(audit.get("changedChkBytes", [])) != 6:
        parser.error("Map audit does not describe the exact six-byte safety repair")
    output = args.output.resolve(); output.mkdir(parents=True, exist_ok=True)
    args.compile_lock.parent.mkdir(parents=True, exist_ok=True)
    before = sources()
    inputs = {str(path.resolve()): sha(path) for path in (
        args.original, args.repaired, args.map_audit,
        *(args.data / name for name in ("StarDat.mpq", "BrooDat.mpq", "patch_rt.mpq")))}
    binary = output / "native-poker117"; receipt = output / "binary-sources.json"
    errors = []; steps = []; runs = []

    def run(name, command, timeout=1800):
        work = output / name; work.mkdir(exist_ok=True); log = work / "run.log"
        for old in work.glob("*.ppm"): old.unlink()
        start = time.monotonic()
        with log.open("w") as stream:
            try:
                code = subprocess.run(list(map(str, command)), cwd=work, env=os.environ.copy(), stdout=stream, stderr=subprocess.STDOUT, timeout=timeout).returncode
            except subprocess.TimeoutExpired:
                code = -1; stream.write("\nTIMEOUT\n")
            except OSError as error:
                code = -2; stream.write(f"\nEXECUTION ERROR: {error}\n")
        results = []; parse_errors = []
        for line in log.read_text(errors="replace").splitlines():
            if line.startswith("RESULT "):
                try:
                    row = json.loads(line[7:])
                    if not isinstance(row, dict): raise ValueError("RESULT must be an object")
                    results.append(row)
                except (ValueError, json.JSONDecodeError) as error: parse_errors.append(str(error))
        print(name, code, flush=True)
        if code: print(log.read_text(errors="replace")[-2200:], flush=True)
        return {"name": name, "command": list(map(str, command)), "exitCode": code,
                "seconds": round(time.monotonic() - start, 2), "summary": results[-1] if results else {},
                "resultCount": len(results), "resultParseErrors": parse_errors,
                "log": str(log), "logSha256": sha(log),
                "captures": [{"path": str(path), "sha256": sha(path)} for path in sorted(work.glob("*.ppm"))]}

    built = False
    if args.skip_build:
        try:
            old = json.loads(receipt.read_text())
            built = old["sources"] == before and old["binary"] == sha(binary)
            if not built: errors.append("Stale Poker binary or source receipt")
        except (OSError, ValueError, KeyError) as error: errors.append(str(error))
    else:
        steps.append(run("compile-smacker", ["flock", args.compile_lock.resolve(), "gcc", "-O2", "-c", ROOT / "vendor/libsmacker/smacker.c", "-o", output / "smacker.o"]))
        if steps[-1]["exitCode"] == 0:
            steps.append(run("compile-native", ["flock", args.compile_lock.resolve(), "g++", "-std=c++17", "-O1", "-g0", "-rdynamic", "-pthread", "-DOPENBW_ENABLE_UI", "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER",
                *("-I" + str(ROOT / "native-engine" / directory) for directory in ("", "ui", "web")), ROOT / "tests/native_poker117.cpp", ROOT / "native/generated/wasm_backend.cpp", output / "smacker.o", "-o", binary], 3600))
        built = len(steps) == 2 and all(row["exitCode"] == 0 for row in steps) and before == sources() and binary.is_file()
        if built: receipt.write_text(json.dumps({"sources": before, "binary": sha(binary)}, indent=2) + "\n")

    if built and not args.build_only:
        def context(case):
            name, mode, timing, network, frames, repaired = case
            row = run(name, [binary, args.data.resolve(), (args.repaired if repaired else args.original).resolve(), timing, mode, network, frames])
            summary = row["summary"]; problems = []
            for key, value in {"engineVersion": 117, "passed": True, "mode": mode, "timingProfile": timing, "network": bool(network), "frames": frames, "tokenPreserved": True, "payoutGenerated": False, "slotMachineImplemented": False, "recoveredOperations": 0, "fullPlaythrough": False, "exactSaveRoundtrip": not bool(network)}.items():
                if key not in summary or summary[key] != value or type(summary[key]) is not type(value): problems.append(f"Unexpected RESULT {key}")
            if row["resultCount"] != 1 or row["resultParseErrors"]: problems.append("Expected exactly one valid RESULT")
            if mode in ("safe", "blocked") and (summary.get("enteredSlot") is not False or summary.get("peakSlotControls") != 0): problems.append("Repaired map still admitted slot entry")
            if mode == "original" and (summary.get("enteredSlot") is not True or summary.get("peakSlotControls") != 3): problems.append("Original control did not reproduce trap")
            if mode == "blocked" and summary.get("blockedDestinationVerified") is not True: problems.append("Blocked return not verified")
            if summary.get("peakRound", 0) < 1: problems.append("Normal round did not advance")
            row.update(repairedMap=repaired, assessmentErrors=problems)
            return row
        with ThreadPoolExecutor(max_workers=2) as pool: runs = list(pool.map(context, CASES))

    after = sources(); inputs_after = {path: sha(path) if Path(path).is_file() else None for path in inputs}
    stable = before == after; unchanged = inputs == inputs_after
    normal_play = {}
    for row in runs:
        if row["name"] in ("original-normal-play", "safe-normal-play"):
            normal_play[row["name"]] = [line for line in Path(row["log"]).read_text(errors="replace").splitlines() if line.startswith("GAMEPLAY ")]
    normal_equal = len(normal_play) == 2 and len(normal_play.get("original-normal-play", [])) == 6 and normal_play["original-normal-play"] == normal_play["safe-normal-play"]
    if not args.build_only and not normal_equal: errors.append("Normal-play unit/resource/counter snapshots differ from original control")
    passed = built and not args.build_only and stable and unchanged and not errors and len(runs) == len(CASES) and all(row["exitCode"] == 0 and not row["assessmentErrors"] for row in runs)
    report = {
        "build": 117, "passed": passed, "safeFixValidated": passed, "mapSafe": passed, "slotMachineOperational": False,
        "slotResolved": False, "status": "safe-slot-denial" if passed else "unvalidated",
        "createdUtc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "buildOnly": args.build_only, "buildSucceeded": built, "errors": errors,
        "originalMap": {"path": str(args.original.resolve()), "sha256": MAP_SHA, "bytes": args.original.stat().st_size},
        "repairedMap": {"path": str(args.repaired.resolve()), "sha256": FIXED_SHA, "bytes": args.repaired.stat().st_size},
        "mapAudit": audit, "sourceSha256": before, "sourceSha256After": after,
        "inputSha256": inputs, "inputSha256After": inputs_after,
        "binary": str(binary), "binarySha256": sha(binary) if binary.is_file() else None,
        "binarySourceReceipt": str(receipt), "binarySourceReceiptSha256": sha(receipt) if receipt.is_file() else None,
        "sourcesUnchangedDuringRun": stable, "originalInputsUnchangedDuringRun": unchanged,
        "steps": steps, "runs": runs, "normalPlaySnapshotsMatch": normal_equal,
        "normalPlaySnapshots": normal_play, "mapCount": 1, "mapModified": True,
        "engineMapSpecificPatch": False, "requiresNewMatch": True, "fullPlaythrough": False, "physicalDeviceTested": False,
        "limits": ["Slots are safely unavailable in the repaired solo map; no missing reel producer, cards, or payouts are invented.",
                   "The original map and existing saves are not repaired in place. Import the separate copy and start a new match.",
                   "Blocked-return cases explicitly inject collision fixtures into memory for adverse-state testing; the shipped map contains none.",
                   "The file is a one-human SOLO map; network testing uses that roster, not multiple human players or physical phones.",
                   "The internal title and all map strings/terrain/audio are unchanged; the distinct imported filename identifies the safe copy."]}
    args.report.parent.mkdir(parents=True, exist_ok=True); args.report.write_text(json.dumps(report, indent=2) + "\n")
    return 0 if passed or (args.build_only and built and stable and unchanged) else 1


if __name__ == "__main__":
    raise SystemExit(main())
