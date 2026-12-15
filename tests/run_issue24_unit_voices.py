#!/usr/bin/env python3
"""Exercise speech attribution against real MPQs produced by the normal importer."""
import argparse
import hashlib
import importlib.util
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--json-jar", type=Path)
    parser.add_argument("--tables-dir", type=Path,
                        help="optional directory with extracted stock units.dat, sfxdata.dat, and sfxdata.tbl")
    args = parser.parse_args()
    root = args.root.resolve()
    jar = (args.json_jar or root / "build-native/test-deps/json.jar").resolve()
    src = root / "app/src/main/java"
    pkg = src / "org/openbw/androidtest"
    java_home = os.environ.get("JAVA_HOME")
    java_bin = Path(java_home) / "bin" if java_home else Path("")
    # Only JNI text extraction, Android-facing progress/free-space checks and
    # unrelated network/map entry points are replaced at this host boundary.
    stubs = {
        "NativeBridge": """
          static final java.util.Map<String,byte[]> tables = new java.util.HashMap<>();
          static byte[] archiveText(String path) { return tables.get(path); }
        """,
        "RemasteredPack": """
          interface Progress {}
          static String safePath(String p) { return p; }
          static void requireSpace(java.io.File file,long bytes) {}
          static void check(Progress p,String message,long bytes,long total) {}
        """,
        "NearbyProtocol": "static final int MAX_MAP = 64 * 1024 * 1024;",
        "NativeMapArchive": """
          static void inspect(java.io.File file,long max) { throw new AssertionError("unexpected map import"); }
        """,
    }
    with tempfile.TemporaryDirectory() as work:
        out = Path(work)
        stub_pkg = out / "stubs/org/openbw/androidtest"
        stub_pkg.mkdir(parents=True)
        stub_files = []
        for name, body in stubs.items():
            stub = stub_pkg / (name + ".java")
            stub.write_text("package org.openbw.androidtest;\nfinal class " + name + " {\n" +
                            body + "\n}\n", encoding="utf-8")
            stub_files.append(stub)
        extractor_path = root / "tests/run_lobby_ui94.py"
        spec = importlib.util.spec_from_file_location("method_extractor", extractor_path)
        extractor = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(extractor)
        activity = (pkg / "MainActivity.java").read_text(encoding="utf-8")
        decision = extractor.method(activity, "languageChoiceReady150")
        picker = out / "Issue24VoicePicker.java"
        picker.write_text(Path(__file__).with_name("Issue24VoicePicker.java.in").read_text(encoding="utf-8")
                          .replace("/* LANGUAGE_CHOICE_READY */", decision), encoding="utf-8")
        sources = [picker, pkg / "InstallationArchive140.java", pkg / "LocaleAvailability150.java",
                   pkg / "GameLocales149.java", pkg / "ContentImportTransaction.java"]
        sources.extend(root / "tests" / name for name in (
            "LanguageMatrix1913Test.java", "ContentImportTransaction128Harness.java",
            "Issue24UnitDialogue.java", "Issue24UnitVoices.java", "Issue24Transaction.java"))
        subprocess.run([java_bin / "javac", "--release", "8", "-encoding", "UTF-8",
                        "-cp", jar, "-sourcepath", os.pathsep.join(map(str, [out / "stubs", src])),
                        "-d", out, *stub_files, *sources], check=True)
        subprocess.run([java_bin / "java", "-cp", os.pathsep.join(map(str, [out, jar])),
                        "org.openbw.androidtest.Issue24UnitVoices", out], check=True)
        subprocess.run([java_bin / "java", "-cp", os.pathsep.join(map(str, [out, jar])),
                        "org.openbw.androidtest.ContentImportTransaction128Harness", out / "stock-transactions"], check=True)
        if args.tables_dir:
            inputs = [(args.tables_dir / name).resolve() for name in ("units.dat", "sfxdata.dat", "sfxdata.tbl")]
            exe = out / "dialogue-oracle"
            ref = Path(__file__).with_name("native_unit_dialogue218_oracle.cpp")
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O0", "-pthread",
                            "-I", root / "native-engine", ref, "-o", exe], check=True)
            expected = subprocess.check_output([exe, *inputs])
            output = subprocess.check_output([java_bin / "java", "-cp", os.pathsep.join(map(str, [out, jar])),
                                              "org.openbw.androidtest.Issue24UnitDialogue", *inputs])
            if not expected or expected != output:
                raise SystemExit("Unit-dialogue paths differ from the OpenBW DAT/TBL loader")
            print(f"PASS {len(output.splitlines())} native OpenBW dialogue paths, SHA-256 {hashlib.sha256(output).hexdigest()}")

if __name__ == "__main__":
    main()
