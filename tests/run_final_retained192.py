#!/usr/bin/env python3
"""Recheck retained normal1.9.2 input/text/control features for final build179.

Writes separate current receipts; build178 evidence remains unchanged.
"""
from pathlib import Path
import argparse
import hashlib
import json
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--generation', type=Path, required=True)
    a = p.parse_args()
    out = ROOT/'build-native/final-retained192'
    out.mkdir(parents=True, exist_ok=True)
    commands = [
        ('keyboard', [sys.executable, 'tests/run_final_keyboard192.py']),
        ('controls', [sys.executable, 'tests/run_final_controls192.py']),
        ('i18n', [sys.executable, 'tests/run_normal_i18n192.py',
                  '--java-home', str(ROOT/'.tools/jdk-17.0.21+9'),
                  '--json-jar', str(ROOT/'build-native/json-20240303.jar'),
                  '--generation', str(a.generation),
                  '--output', str(out/'i18n'),
                  '--report', str(ROOT/'validation/final-i18n192.json')])]
    sources = {str(Path(__file__).relative_to(ROOT)): sha(__file__)}
    steps = []
    receipts = {}
    for name, command in commands:
        started = time.monotonic()
        run = subprocess.run(command, cwd=ROOT, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log = out/(name+'.log')
        log.write_text(run.stdout)
        print(name, 'PASS' if run.returncode == 0 else 'FAIL', flush=True)
        if run.returncode:
            print(run.stdout[-8000:])
            raise SystemExit(run.returncode)
        receipt = ROOT/f'validation/final-{name}192.json'
        data = json.loads(receipt.read_text())
        assert data['passed'] is True
        for path, digest in data['sourceSha256'].items():
            assert sha(ROOT/path) == digest, ('Changed test input', path)
            if path in sources:
                assert sources[path] == digest, ('Source changed between suites', path)
            sources[path] = digest
        receipts[str(receipt.relative_to(ROOT))] = sha(receipt)
        steps.append({'name': name, 'passed': True,
                      'seconds': round(time.monotonic()-started, 3),
                      'logSha256': sha(log)})
    assert all(sha(ROOT/path) == digest for path, digest in sources.items())
    report = {'passed': True, 'version': '1.9.2', 'build': 179,
              'sourceSha256': sources, 'sourcesUnchangedDuringRun': True,
              'receipts': receipts, 'steps': steps,
              'physicalAndroidTested': False,
              'scope': 'Fresh execution of retained editor/focus, conditional side controls, '
                       'control-group replacement, localized menu metadata and Russian/CJK text regressions. '
                       'Campaign/profile/import tests are separate final-app/import gates.',
              'limits': ['Host Android/Canvas adapters execute production methods; '
                         'no physical phone or Fossify test.',
                         'Graphics-effect correctness is covered by final-effects192, '
                         'not this retained input/text suite.']}
    (ROOT/'validation/final-retained192.json').write_text(json.dumps(report, indent=2)+'\n')
    print('PASS retained normal1.9.2 features for build179')


if __name__ == '__main__':
    main()
