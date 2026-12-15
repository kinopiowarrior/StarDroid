#!/usr/bin/env python3
"""Run production order/group and multiplayer waiting regressions without game assets."""
import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--json-jar", type=Path, default=root / "build-native/test-deps/json.jar",
                    help="Path to the org.json implementation used by the JVM room tests")
options = parser.parse_args()

with TemporaryDirectory() as temp:
    build = Path(temp)
    orders = build / "sc4j-order-groups"
    subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17", "-O0",
                    "-Inative-engine", "tests/sc4j_order_groups.cpp", "-o", orders],
                   cwd=root, check=True)
    subprocess.run([orders], check=True)

    bundled = root / ".tools/jdk-17.0.21+9/bin"
    javac = bundled / "javac" if (bundled / "javac").exists() else "javac"
    java = bundled / "java" if (bundled / "java").exists() else "java"
    jar = options.json_jar.resolve()
    tests = ["RoomWaitingDetailsTest", "RoomDrop105Test", "RoomMatchTest"]
    subprocess.run([javac, "-cp", jar, "-d", build, "-sourcepath", "app/src/main/java",
                    *[f"tests/{name}.java" for name in tests]], cwd=root, check=True)
    for name in tests:
        subprocess.run([java, "-cp", os.pathsep.join([str(jar), temp]),
                        "org.openbw.androidtest." + name], cwd=root, check=True)
