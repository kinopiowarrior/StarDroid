#!/usr/bin/env python3
"""Verify installation-import translations and production PortText behavior.

Requires a JDK (JAVA_HOME or javac/java on PATH). Uses no Android SDK, original
StarCraft data, private build files, network access or previous release checkout.
"""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
TABLE = ROOT / 'app/src/main/assets/native/ui-languages.tsv'
HARNESS = ROOT / 'tests/ImportLanguages144Test.java'
OUT = ROOT / 'build-native/import-languages144'
OUT.mkdir(parents=True, exist_ok=True)


def tool(name):
    java_home = os.environ.get('JAVA_HOME')
    candidate = Path(java_home) / 'bin' / name if java_home else None
    if candidate and candidate.is_file():
        return str(candidate)
    found = shutil.which(name)
    if not found:
        raise RuntimeError('A JDK is required: set JAVA_HOME or add ' + name + ' to PATH')
    return found


rows = [line.split('\t') for line in TABLE.read_text().splitlines()
        if line and not line.startswith('#')]
assert all(len(row) == 9 and all(row) for row in rows), 'Missing translation column or value'
entries = {row[0]: row for row in rows}
assert len(entries) == len(rows), 'Duplicate English translation key'
match = re.search(r'String\[\] keys=new String\[\]\{(.*?)\};', HARNESS.read_text(), re.S)
assert match, 'Import string list missing from harness'
keys = json.loads('[' + match.group(1) + ']')
assert len(keys) == 11 and len(set(keys)) == len(keys)
for key in keys:
    assert key in entries, 'Missing import string: ' + key
    for token in ['StarDat.mpq', 'BrooDat.mpq', 'Patch_rt.mpq', 'Install.exe', 'Data', '.build.info', 'ZIP', 'RAR']:
        if token in key:
            assert all(token in value for value in entries[key]), (key, token)

classes = OUT / 'classes'
classes.mkdir(exist_ok=True)
subprocess.run([tool('javac'), '-encoding', 'UTF-8', '-d', str(classes),
                str(SRC / 'PortText.java'), str(HARNESS)], check=True)
result = subprocess.run([tool('java'), '-cp', str(classes),
                         'org.openbw.androidtest.ImportLanguages144Test', str(TABLE)],
                        capture_output=True, text=True)
print(result.stdout + result.stderr, end='')
result.check_returncode()
assert 'PASS 425 checks' in result.stdout

# Dialog APIs do not use MainActivity's translated text/button helpers, so their
# literal labels must be resolved explicitly before they reach the platform UI.
main = (SRC / 'MainActivity.java').read_text()
for key in [keys[i] for i in [0, 1, 2, 3, 6, 7]]:
    assert 'PortText.text(' + json.dumps(key) + ')' in main, 'Untranslated picker: ' + key
assert 'v.setText(PortText.text(value));' in main
assert 'v.setText(PortText.text(title));' in main

files = [Path(__file__), HARNESS, TABLE, SRC / 'PortText.java', SRC / 'MainActivity.java']
report = {
    'passed': True,
    'physicalAndroid': False,
    'checks': 425,
    'rows': len(rows),
    'columns': 9,
    'uniqueKeys': True,
    'newKeys': keys,
    'result': result.stdout.strip(),
    'scope': 'Production PortText with 11 installation-import strings across nine UI languages; '
             'idempotence, multiline instructions, literal filenames, language switching, '
             'table schema/uniqueness and picker translation wiring. No physical Android claim.',
    'sourceSha256': {str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
                     for path in files},
}
validation = ROOT / 'validation/import-languages144.json'
validation.parent.mkdir(exist_ok=True)
validation.write_text(json.dumps(report, indent=2) + '\n')
print('Wrote ' + str(validation.relative_to(ROOT)))
