#!/usr/bin/env python3
"""Run the saved-match settings migration checks with the production setup reader."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
jdk = root / '.tools/jdk-17.0.21+9/bin'
src = root / 'app/src/main/java'
deps = os.pathsep.join(map(str, [root/'build-native/json-20240303.jar', root/'.tools/android-35/android.jar']))
def tool(name):
    return str(jdk / name) if (jdk / name).exists() else shutil.which(name)
with tempfile.TemporaryDirectory() as temp:
    subprocess.run([tool('javac'), '--release', '8', '-encoding', 'UTF-8', '-d', temp,
                    '-cp', deps, '-sourcepath', str(src), root / 'tests/SavedSettings199Test.java'], check=True)
    subprocess.run([tool('java'), '-cp', temp + os.pathsep + deps,
                    'org.openbw.androidtest.SavedSettings199Test'], check=True)
