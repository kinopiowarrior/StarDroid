#!/usr/bin/env python3
"""Run the production startup tracer against a deterministic clock and queued logger."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def jdk_tool(name, root):
    detected = shutil.which(name)
    if detected:
        return detected
    if os.environ.get("JAVA_HOME"):
        candidate = Path(os.environ["JAVA_HOME"]) / "bin" / name
    else:
        candidate = next((root / ".tools").glob("jdk*/bin/" + name))
    return str(candidate.resolve())


def main():
    root = Path(__file__).resolve().parents[1]
    source = root / "app/src/main/java/org/openbw/androidtest/LaunchTiming205.java"
    harness = root / "tests/LaunchTiming206Test.java"
    with tempfile.TemporaryDirectory(prefix="stardroid-launch-timing-") as directory:
        subprocess.run([jdk_tool("javac", root), "-encoding", "UTF-8", "-d", directory,
                        str(source), str(harness)], check=True)
        subprocess.run([jdk_tool("java", root), "-cp", directory,
                        "org.openbw.androidtest.LaunchTiming206Test"], check=True)


if __name__ == "__main__":
    main()
