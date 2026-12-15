"""Run the production HUD presentation methods on a recording Java canvas."""
import argparse
import subprocess
import tempfile
from pathlib import Path
from run_lobby_ui94 import method

root = Path(__file__).resolve().parents[1]
args = argparse.ArgumentParser(description=__doc__)
args.add_argument('--java-home', required=True, type=Path)
jdk = args.parse_args().java_home / 'bin'
hud = (root / 'app/src/main/java/org/openbw/androidtest/NativeHud.java').read_text()
hud = hud.replace('  static int ', '  public static int ').replace('  static long ', '  public static long ')
methods = ['resourceAmount224', 'drawResources', 'nextResourceAmount224', 'drawDetails', 'order', 'number', 'supplyLabel']
body = '\n'.join(method(hud, name) for name in methods)
template = (root / 'tests/Hud224Harness.java.in').read_text()
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp) / 'Hud224Harness.java'
    path.write_text(template.replace('/* PRODUCTION */', body))
    subprocess.run([jdk / 'javac', path], check=True)
    subprocess.run([jdk / 'java', '-cp', tmp, 'Hud224Harness'], check=True)
