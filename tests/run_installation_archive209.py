#!/usr/bin/env python3
"""Exercise the Classic archive writer against changing removable-storage metadata."""
import argparse
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--tools', type=Path, default=root / '.tools')
parser.add_argument('--json-jar', type=Path, default=root / 'build-native/json-20240303.jar')
args = parser.parse_args()
javac = next(args.tools.glob('jdk*/bin/javac'))
android = args.tools / 'android-35/android.jar'
package = 'org.openbw.androidtest.InstallationArchive209Test'
with tempfile.TemporaryDirectory() as directory:
    temp = Path(directory)
    cp = ':'.join(str(path) for path in (temp, args.json_jar, android))
    subprocess.run([javac, '--release', '8', '-encoding', 'UTF-8', '-cp', cp,
                    '-sourcepath', root / 'app/src/main/java', '-d', temp,
                    root / 'tests/InstallationArchive209Test.java', root / 'tests/ImportText209Test.java'], check=True)
    subprocess.run([javac.with_name('java'), '-ea', '-cp', cp, package, temp / 'cases'], check=True)
    subprocess.run([javac.with_name('java'), '-ea', '-cp', cp, 'org.openbw.androidtest.ImportText209Test',
                    root / 'app/src/main/assets/native/ui-languages.tsv', temp / 'locales'], check=True)
