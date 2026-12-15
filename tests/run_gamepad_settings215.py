#!/usr/bin/env python3
"""Run the in-game Gamepad menu callbacks with an in-memory Android preference store."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

from run_lobby_ui94 import method

ROOT = Path(__file__).resolve().parents[1]
JAVA = ROOT / 'app/src/main/java/org/openbw/androidtest'
parser = argparse.ArgumentParser(description=__doc__)
for option in ['java-home', 'android-jar', 'json-jar']:
    parser.add_argument('--' + option, required=True, type=Path)
args = parser.parse_args()
surface = (JAVA / 'NativeSurface.java').read_text()
methods = '\n'.join(method(surface, name) for name in [
    'drawGamepadSettings', 'gamepadSettingsBack', 'changeGamepad'])
harness = (ROOT / 'tests/GamepadSettings215Test.java.in').read_text()
classpath = os.pathsep.join(str(p.resolve()) for p in [args.json_jar, args.android_jar])
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / 'GamepadSettings215Test.java'
    source.write_text(harness.replace('/* MENU_METHODS */', methods))
    subprocess.run([args.java_home / 'bin/javac', '--release', '8', '-cp', classpath,
                    '-d', tmp, source, JAVA / 'GamepadControls.java', JAVA / 'GamepadSettings.java'], check=True)
    subprocess.run([args.java_home / 'bin/java', '-cp', tmp + os.pathsep + classpath,
                    'org.openbw.androidtest.GamepadSettings215Test'], check=True)
