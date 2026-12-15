#!/usr/bin/env python3
"""Run full production larva-card regression against candidate and pinned 1.9.3."""
from pathlib import Path
import datetime
import hashlib
import json
import os
import shutil
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build-native/normal194-larva'
REPORT = ROOT / 'validation/normal194-larva.json'
BASELINE_SANDBOX = 'bb538c468a177ab8efbc7e8a34d57d6cac50731468e4e889fb07824658238234'

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def sources():
    paths = [p for folder in ('native-engine', 'native') for p in (ROOT / folder).rglob('*')
             if p.is_file() and p.suffix in ('.h', '.hpp', '.cpp')]
    paths += [ROOT / name for name in ('tests/native_larva183.cpp', 'tests/run_normal194_larva.py',
              'patches/native-larva183.patch', 'patches/native-spore183.patch', 'scripts/prepare_native.py')]
    return {str(p.relative_to(ROOT)): sha(p) for p in sorted(set(paths))}

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    baseline = OUT / 'baseline'
    (baseline / 'web').mkdir(parents=True, exist_ok=True)
    shutil.copyfile(ROOT / 'native-engine/web/sandbox.h', baseline / 'web/sandbox.h')
    # Reverse both disjoint new hunks in an isolated overlay. Its hash must match
    # the last published native build before we treat this as a 1.9.3 comparison.
    for patch in ('native-spore183.patch', 'native-larva183.patch'):
        result = subprocess.run(['patch', '--batch', '--reverse', '-p1', '-i', str(ROOT / 'patches' / patch)],
                                cwd=baseline, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=True)
        print(result.stdout.strip(), flush=True)
    actual_baseline = sha(baseline / 'web/sandbox.h')
    assert actual_baseline == BASELINE_SANDBOX, 'Baseline overlay differs from verified 1.9.3 native input'
    published = json.loads((ROOT / 'validation/webfix180-android-build.json').read_text())
    assert published['sourceSha256']['native-engine/web/sandbox.h'] == BASELINE_SANDBOX
    before = sources()
    compiler = os.environ.get('CXX', 'g++')
    flags = ['-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
             '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    includes = ['-I' + str(ROOT / 'native-engine' / part) for part in ('', 'ui', 'web')]
    steps = []
    def run(name, command):
        command = list(map(str, command))
        start = time.monotonic()
        result = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, timeout=900)
        log = OUT / (name + '.log'); log.write_text(result.stdout)
        row = dict(name=name, command=command, exitCode=result.returncode,
                   elapsedSeconds=round(time.monotonic() - start, 3),
                   log=str(log.relative_to(ROOT)), logSha256=sha(log), output=result.stdout.strip())
        steps.append(row)
        print(name + ': ' + (result.stdout.strip() or 'exit ' + str(result.returncode)), flush=True)
        return result
    for name, overlay in (('candidate', []), ('baseline', ['-I' + str(baseline / 'web'), '-I' + str(ROOT / 'native-engine/web')])):
        binary = OUT / ('native-larva183-' + name)
        result = run('compile-' + name, [compiler, *flags, *overlay, *includes,
            ROOT / 'tests/native_larva183.cpp', ROOT / 'native/generated/wasm_backend.cpp', '-o', binary])
        if result.returncode:
            raise RuntimeError('Host fixture compilation failed; see ' + name + ' log')
        result = run('run-' + name, [binary])
        if name == 'candidate':
            assert result.returncode == 0
            rows = [json.loads(line[7:]) for line in result.stdout.splitlines() if line.startswith('RESULT ')]
            assert rows and rows[-1]['passed'] is True
            summary = rows[-1]
        else:
            assert result.returncode == 1
            assert 'FAIL Select Larva missing while parent researches/upgrades' in result.stdout
    after = sources()
    report = dict(build=183, version='1.9.4', passed=before == after,
        createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        sourceStableDuringRun=before == after, sourceSha256=before,
        baselineSandboxSha256=actual_baseline, baselineExpectedFailure=True,
        baselineFailure='Select Larva missing while parent researches/upgrades',
        summary=summary, steps=steps,
        binarySha256={name: sha(OUT / ('native-larva183-' + name)) for name in ('candidate', 'baseline')},
        scope=[
            'Actual play_ui refresh_card, card_for_unit, run_command, select_units_of_type and order methods compiled from production headers.',
            'Hatchery, Lair and Hive research and upgrade states; both local 3-larva and global 12-larva selection modes.',
            'Hotkey and command-index dispatch; hidden/dead/enemy/wrong-type filtering; empty local selection retains established clear-selection behavior.',
            'No emitted game order or resource/progress mutation on selection; actual research/upgrade order tick continues; Cancel still emits its exact packet.',
            'Enemy, observer, incomplete busy and ungrounded busy guards; unrelated buildings and existing morph/construction cards retained.'
        ],
        limitations=[
            'Controlled synthetic engine records and empty label table; no proprietary game assets or new map playthrough.',
            'Audio host endpoints are inert; command, selection and order functions are unchanged production implementations.',
            'No physical Android device test or rendered visual assertion.'
        ])
    REPORT.write_text(json.dumps(report, indent=2) + '\n')
    assert report['passed'], 'Production source changed while testing'
    print(str(REPORT.relative_to(ROOT)) + ': PASS', flush=True)

if __name__ == '__main__':
    main()
