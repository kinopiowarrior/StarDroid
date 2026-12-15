#!/usr/bin/env python3
"""Exercise Android peer handshakes and matching-build sessions in the production state machines."""
import json
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "app/src/main/java/org/openbw/androidtest"
JDK = ROOT / ".tools/jdk-17.0.21+9/bin"
JAR = ROOT / "build-native/json-20240303.jar"

sources = ("GameChat203 PortText MatchSetup RoomProtocol RoomSnapshot RoomMatch NearbyProtocol NearbyMapCodec "
           "NearbyMatch MatchSnapshot EudPause104 PlayerNames96 CoreDataDiagnostics139 EudMapProfile171").split()
with tempfile.TemporaryDirectory() as directory:
    output = Path(directory)
    locale = output / "GameLocales149.java"
    locale.write_text("package org.openbw.androidtest; final class GameLocales149 { static String installedText(String s){return null;} }")
    fixtures = [ROOT / "tests" / (name + ".java") for name in ("Protocol174Test", "RoomMatchTest", "MultiplayerOptions171Test")]
    subprocess.run([JDK / "javac", "--release", "8", "-encoding", "UTF-8", "-cp", JAR, "-d", output, locale,
                    *(SRC / (name + ".java") for name in sources), *fixtures], check=True)
    incompatible = [198, 200, 207, 216, 218]
    result = subprocess.check_output([JDK / "java", "-cp", str(output) + os.pathsep + str(JAR),
                                      "org.openbw.androidtest.Protocol174Test", "217", *map(str, incompatible)], text=True)
    data = json.loads(next(line[7:] for line in result.splitlines() if line.startswith("RESULT ")))
    assert data["passed"] and data["build"] == 217
    data["incompatibleBuildsTested"] = incompatible
    data["scope"] = "RoomMatch and NearbyMatch with in-process peer transports and a deterministic test engine."
    (ROOT / "validation/protocol217.json").write_text(json.dumps(data, indent=2) + "\n")
    print(result, end="")
