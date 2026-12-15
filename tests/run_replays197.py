#!/usr/bin/env python3
"""Run bounded replay, save, corpus or host CPU checks; all generated files stay in --work."""
import argparse
import hashlib
import json
import os
import platform
import re
import shlex
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PINNED = ROOT / "tests/replay197-corpus.json"


def digest(path):
    fingerprint = hashlib.sha256()
    with path.open("rb") as stream:
        for part in iter(lambda: stream.read(1024 * 1024), b""):
            fingerprint.update(part)
    return fingerprint.hexdigest()


def compile_driver(work):
    compiler = shlex.split(os.environ.get("CXX", "c++"))
    cc = shlex.split(os.environ.get("CC", "cc"))
    flags = ["-std=c++17", "-O1", "-g0", "-pthread", "-DOPENBW_ENABLE_UI",
             "-DOPENBW_NO_SDL_IMAGE", "-DOPENBW_NO_SDL_MIXER",
             "-Inative-engine", "-Inative-engine/ui", "-Inative-engine/web"]
    signature = [*compiler, *cc, *flags, subprocess.check_output(compiler + ["--version"], cwd=ROOT, text=True).splitlines()[0]]
    binary = work / "native-replays197"
    cache = work / "native-inputs.json"
    if binary.exists() and cache.exists():
        cached = json.loads(cache.read_text())
        if cached.get("version") == 2 and cached["compiler"] == signature and all(
            (ROOT / name).is_file() and digest(ROOT / name) == value for name, value in cached["files"].items()
        ):
            return binary

    sources = [("vendor/libsmacker/smacker.c", cc + ["-O1"]),
               ("native/generated/wasm_backend.cpp", compiler + flags),
               ("tests/native_replays197.cpp", compiler + flags)]
    for attempt in range(2):
        files = set()
        objects = []
        for source, command in sources:
            dep = subprocess.check_output(command + ["-MM", "-MT", "object", source], cwd=ROOT, text=True)
            names = shlex.split(dep.replace(chr(92) + "\n", " ").partition(":")[2])
            files.update(names)
        before = {name:digest(ROOT / name) for name in sorted(files)}
        for source, command in sources:
            obj = work / (Path(source).stem + ".o")
            subprocess.run(command + ["-c", source, "-o", str(obj)], cwd=ROOT, check=True)
            objects.append(str(obj))
        temporary = work / "native-replays197.new"
        subprocess.run(compiler + ["-pthread", *objects, "-o", str(temporary)], cwd=ROOT, check=True)
        if all(digest(ROOT / name) == value for name, value in before.items()):
            temporary.replace(binary)
            cache.write_text(json.dumps({"version":2, "compiler":signature, "files":before}, indent=2))
            return binary
        print("Simulation inputs changed during compilation. Retrying.", flush=True)
    raise RuntimeError("Simulation inputs changed twice during compilation")


def execute(binary, args, mode, file, label, golden=None, expected=None, frame_cap=256):
    cmd = [str(binary), str(args.core), mode, str(file), str(frame_cap)]
    try:
        proc = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=180)
    except subprocess.TimeoutExpired:
        return {"case":label, "status":"fail", "reason":"180-second case timeout"}
    log = proc.stdout
    log_path = args.work / (re.sub(r"[^A-Za-z0-9._-]", "_", label) + ".log")
    log_path.write_text(log)
    trace = [s.split()[2] for s in log.splitlines() if s.startswith("TRACE ")]
    result = {"case":label, "status":"pass", "log":log_path.name,
              "checks":[s[6:] for s in log.splitlines() if s.startswith("CHECK ")]}
    failure = re.search(r"^CASE_FAILURE (\d+) (.+)$", log, re.M)
    if expected:
        if proc.returncode and failure and int(failure[1]) == expected["frame"] and failure[2] == expected["reason"]:
            result.update(status="expected rejection", frame=expected["frame"], reason=expected["reason"])
        else:
            result.update(status="fail", reason="Expected rejection changed or unexpectedly passed", observed=log[-400:])
    elif proc.returncode or "PASS" not in log.splitlines():
        result.update(status="fail", frame=int(failure[1]) if failure else None,
                      reason=failure[2] if failure else log[-400:])
    elif golden is not None:
        for idx in range(max(len(trace), len(golden))):
            if idx >= len(trace) or idx >= len(golden) or trace[idx] != golden[idx]:
                result.update(status="fail", frame=idx+1, reason="State trace first differed from the pinned reference")
                break
        result["goldenFrames"] = len(golden)
    if mode == "benchmark" and result["status"] == "pass":
        windows = [float(s.split()[1]) for s in log.splitlines() if s.startswith("WINDOW ")]
        cpu = [float(s.split()[1]) for s in log.splitlines() if s.startswith("CPU_WINDOW ")]
        if len(windows) != 5 or len(cpu) != 5:
            result.update(status="fail", reason="Expected five timed windows")
        else:
            result.update(framesPerWindow=1000, wallMilliseconds=windows, medianWallMilliseconds=statistics.median(windows),
                          cpuMilliseconds=cpu, medianCpuMilliseconds=statistics.median(cpu))
    if file.is_file():
        result["inputSha256"] = digest(file)
    print(label, result["status"], result.get("frame",""), result.get("reason",""), flush=True)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--core", required=True, type=Path)
    parser.add_argument("--work", required=True, type=Path)
    parser.add_argument("--suite", choices=["all","conformance","corpus","benchmark"], default="all")
    parser.add_argument("--community", type=Path, help="Optional src/cli of alexpineda/downgrade-replay commit 356c283; six pinned .rep files")
    parser.add_argument("--previous-build197", type=Path, help="Optional genuine 1.9.16 recording")
    parser.add_argument("--previous-replay", type=Path, help="Optional genuine build-196 recording")
    parser.add_argument("--replay", action="append", default=[], type=Path, help="Additional replay for bounded repeated playback; maximum eight")
    args = parser.parse_args()
    if len(args.replay) > 8:
        parser.error("--replay supports at most eight additional recordings per run")
    args.core, args.work = args.core.resolve(), args.work.resolve()
    if args.community: args.community = args.community.resolve()
    args.work.mkdir(parents=True, exist_ok=True)
    for archive in ("StarDat.mpq","BrooDat.mpq","patch_rt.mpq"):
        if not (args.core / archive).is_file():
            parser.error("Missing required game data: " + archive)
    binary = compile_driver(args.work)
    oracle = json.loads(PINNED.read_text())
    results = []
    previous = ROOT / "tests/fixtures/ums-same-force-build195.rep"
    def run(mode, path, label, **kwargs):
        results.append(execute(binary, args, mode, path, label, **kwargs))
    def run_suite(name):
        return args.suite in ("all", name)
    if run_suite("conformance") or run_suite("corpus"):
        maps = args.work / "generated-maps"
        subprocess.run([sys.executable, "tests/create_ums_fixtures89.py", "--output-dir", str(maps)],
                       cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
    if run_suite("conformance"):
        run("trigger-save", maps / "ums89-settings.scx", "save-active-trigger-wait")
        run("conformance", previous, "replay-save-conformance")
        if args.previous_build197: run("previous197",args.previous_build197.resolve(),"recording-build197")
        if args.previous_replay: run("previous", args.previous_replay.resolve(), "recording-build196")
    if run_suite("corpus"):
        run("ums", maps / "ums89-settings-human-only.scx", "ums-allied-triggers", golden=oracle["traces"]["ums"])
        run("corpus", previous, "recording-build195", golden=oracle["traces"]["build195"])
        run("unsupported-mode", previous, "rejected-game-mode", expected={
            "frame":0, "reason":"Only melee, free-for-all, One on One, Top vs Bottom and Use Map Settings replays are supported."})
        for n, path in enumerate(args.replay):
            run("corpus", path.resolve(), f"extra-{n}-{path.name}")
        if args.community:
            for fixture in oracle["community"]:
                path=args.community / fixture["file"]
                if not path.is_file() or digest(path)!=fixture["sha256"]:
                    results.append({"case":fixture["file"],"status":"fail","reason":"Pinned fixture missing or digest differs"})
                    continue
                run("corpus", path, fixture["file"], golden=oracle["traces"].get(fixture["file"]),
                    expected=fixture.get("expected"))
    if run_suite("benchmark"):
        bench = args.work / "weave-ai-benchmark.rep"
        run("make-benchmark", bench, "record-weave-ai")
        run("benchmark", bench, "weave-ai-cpu")
        if args.community:
            for item in oracle["community"]:
                if "expected" in item: continue
                path = args.community / item["file"]
                if path.is_file() and digest(path)==item["sha256"]:
                    run("benchmark", path, "cpu-"+path.name)
                else:
                    results.append({"case":str(path.name),"status":"fail","reason":"Benchmark input digest differs"})
    report = {"suite":args.suite,"passed":all(r["status"]!="fail" for r in results),"cases":results,
              "communityCorpus":"included" if args.community else "not run; no community directory supplied",
              "platform":platform.machine(),"benchmark":"Host CPU, -O1, single-threaded simulation, one untimed warm-up and five windows. No GPU rendering or load time.",
              "androidCpu":"not run; no Android device attached"}
    (args.work / f"results-{args.suite}.json").write_text(json.dumps(report,indent=2)+"\n")
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
