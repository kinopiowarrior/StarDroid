#!/usr/bin/env python3
"""Run shared archive import logic with synthetic ZIPs and a RAR routing double."""
from pathlib import Path
import argparse
import hashlib
import importlib.util
import json
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "app/src/main/java/org/openbw/androidtest"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--java-home", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--report", type=Path, default=ROOT / "validation/archive-imports128.json")
    args = parser.parse_args()
    output = args.output.resolve()
    assert not output.is_relative_to(ROOT), "Keep generated fixtures outside source package"
    output.mkdir(parents=True, exist_ok=True)
    for name in ["work", "classes", "src", "fixtures"]:
        path = output / name
        if path.exists():
            shutil.rmtree(path)
        path.mkdir()
    spec = importlib.util.spec_from_file_location("fixtures128", ROOT / "tests/archive_import_fixtures128.py")
    fixtures = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(fixtures)
    fixtures.make(output / "fixtures")
    stub = output / "src/NativeArchive.java"
    stub.write_text((ROOT / "tests/ArchiveImports128NativeStub.java.in").read_text())
    tracked = [SRC / "ArchiveImports.java", SRC / "ZipImportBounds.java", ROOT / "tests/ArchiveImports128Test.java",
               ROOT / "tests/ArchiveImports128NativeStub.java.in", ROOT / "tests/archive_import_fixtures128.py", Path(__file__)]
    hashes = lambda: {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
    before = hashes()
    compile_run = subprocess.run([str(args.java_home / "bin/javac"), "--release", "8", "-encoding", "UTF-8", "-d", str(output / "classes"),
                                  str(SRC / "ArchiveImports.java"), str(SRC / "ZipImportBounds.java"), str(stub), str(ROOT / "tests/ArchiveImports128Test.java")],
                                 capture_output=True, text=True)
    (output / "compile.log").write_text(compile_run.stdout + compile_run.stderr)
    if compile_run.returncode:
        raise RuntimeError(compile_run.stdout + compile_run.stderr)
    run = subprocess.run([str(args.java_home / "bin/java"), "-Xmx256m", "-cp", str(output / "classes"),
                          "org.openbw.androidtest.ArchiveImports128Test", str(output / "fixtures"), str(output / "work")],
                         capture_output=True, text=True, timeout=180)
    (output / "run.log").write_text(run.stdout + run.stderr)
    print(run.stdout + run.stderr, end="")
    run.check_returncode()
    result = json.loads(next(line[7:] for line in run.stdout.splitlines() if line.startswith("RESULT ")))
    assert before == hashes(), "Production/test sources changed during verification"
    report = {**result, "sourceSha256": before, "inputsUnchangedDuringExecution": True,
              "testCases": [line[5:] for line in run.stdout.splitlines() if line.startswith("PASS ")],
              "scope": "Production Java ArchiveImports and ZipImportBounds. Synthetic ZIP/ZIP64 fixtures exercise extraction, integrity, limits and cleanup; a native-reader double exercises RAR routing, volume order, callback/filter/limit propagation and failed-extraction cleanup. Actual RAR decompression and physical Android providers are validated separately.",
              "physicalAndroidTested": False, "nativeRarDecoderTestedByThisSuite": False}
    args.report.write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
