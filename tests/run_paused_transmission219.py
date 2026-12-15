#!/usr/bin/env python3
"""Exercise campaign pause/resume presentation, save ownership and queue handling."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--java-home", type=Path, required=True)
parser.add_argument("--json-jar", type=Path, required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
src = root / "app/src/main/java/org/openbw/androidtest"
classes = ["NativeCampaign", "NativeMapInfo", "NativeScenarioText", "MapExpansion116", "GameLanguage"]
with tempfile.TemporaryDirectory() as out:
    subprocess.run([args.java_home / "bin/javac", "--release", "8", "-encoding", "UTF-8",
                    "-cp", args.json_jar, "-d", out, *[src / (name + ".java") for name in classes],
                    root / "tests/PausedTransmission219Test.java"], check=True)
    subprocess.run([args.java_home / "bin/java", "-cp", out + os.pathsep + str(args.json_jar),
                    "org.openbw.androidtest.PausedTransmission219Test"], check=True)
