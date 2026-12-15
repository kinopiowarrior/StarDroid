#!/usr/bin/env python3
"""Rebuild retained ordinary UMS integration fixtures against the current109 engine."""
from pathlib import Path
import argparse
import datetime
import hashlib
import json
import os
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def sources():
    suffixes = ('.h', '.hpp', '.c', '.cc', '.cpp', '.cxx', '.inc', '.ipp', '.inl')
    files = [p for directory in ('native-engine', 'native', 'vendor')
             for p in (ROOT / directory).rglob('*') if p.is_file() and p.suffix in suffixes]
    files += [ROOT / 'tests' / name for name in (
        'retained109_ums.cpp', 'native_ums_integration89.cpp', 'create_ums_fixtures89.py')]
    files += [ROOT / 'scripts/rebuild_mission_mpq.py', Path(__file__)]
    return {p.relative_to(ROOT).as_posix(): sha(p) for p in sorted(set(files))}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/ums-retained109')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/ums-retained109.json')
    parser.add_argument('--compile-lock', type=Path, required=True)
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    before = sources()
    inputs = {str((args.data / n).resolve()): sha(args.data / n)
              for n in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
    fixture_dir = out / 'fixtures'
    binary = out / 'native-ums-retained109'
    steps = []
    generated = {}
    checks = 0
    groups = []
    complete = False

    def run(name, command):
        if name in ('smacker', 'compile'):
            command = ['flock', args.compile_lock, *command]
        result = subprocess.run(list(map(str, command)), cwd=ROOT, capture_output=True,
                                text=True, timeout=1200)
        log = out / (name + '.log')
        log.write_text(result.stdout + result.stderr)
        print(name, 'PASS' if result.returncode == 0 else 'FAIL', flush=True)
        steps.append({'name': name, 'command': list(map(str, command)),
                      'passed': result.returncode == 0, 'exitCode': result.returncode,
                      'log': str(log), 'logSha256': sha(log), 'output': log.read_text().strip()})
        if result.returncode:
            raise RuntimeError(name + ' failed: ' + str(log))
        return log.read_text()

    try:
        run('generate', [sys.executable, ROOT / 'tests/create_ums_fixtures89.py',
                         '--output-dir', fixture_dir])
        generated = {str(p): sha(p) for p in sorted(fixture_dir.iterdir()) if p.is_file()}
        run('smacker', ['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
                        '-o', out / 'smacker.o'])
        run('compile', [os.environ.get('CXX', 'g++'), '-std=c++17', '-O1', '-g1',
                        '-rdynamic', '-pthread', '-DOPENBW_ENABLE_UI',
                        '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                        *['-I' + str(ROOT / 'native-engine' / n) for n in ('', 'ui', 'web')],
                        ROOT / 'tests/retained109_ums.cpp', ROOT / 'native/generated/wasm_backend.cpp',
                        out / 'smacker.o', '-o', binary])
        output = run('native', [binary, args.data.resolve(), 'fixtures', fixture_dir])
        match = re.search(r'^PASS (\d+) UMS integration checks$', output, re.M)
        if not match:
            raise RuntimeError('Native test omitted the completed integration assertion count')
        checks = int(match.group(1))
        groups = [line for line in output.splitlines() if line.startswith('PASS UMS ')
                  or line.startswith('PASS two-player UMS:') or line.startswith('PASS recycled flight slots:')]
        if len(groups) != 5:
            raise RuntimeError('Not all five retained fixture routes completed')
        complete = True
    finally:
        stable = before == sources()
        input_stable = all(sha(p) == h for p, h in inputs.items())
        generated_stable = bool(generated) and all(sha(p) == h for p, h in generated.items())
        report = {
            'build': 109, 'testedBuild': 109, 'retainedSuiteBuild': 89,
            'passed': complete and stable and input_stable and generated_stable,
            'complete': complete, 'checks': checks, 'fixtureRoutes': groups,
            'sourcesUnchangedDuringRun': stable, 'inputsUnchangedDuringRun': input_stable,
            'generatedInputsUnchangedDuringRun': generated_stable,
            'createdUtc': datetime.datetime.now(datetime.timezone.utc).isoformat(),
            'sourceSha256': before, 'inputSha256': inputs, 'generatedInputSha256': generated,
            'binary': str(binary), 'binarySha256': sha(binary) if binary.exists() else None,
            'results': steps,
            'limits': [
                'Unchanged retained89 ordinary UMS fixture checks: settings/waits, completed defense victory, move-command defeat, cooperative lockstep and recycled slots.',
                'Runs actual native triggers, combat, rendering, save/restore and replay with caller-owned archives; no physical Android test or community-map full playthrough claim.',
                'Retained original CC0 fixtures are regenerated locally; no duplicate map-pack entries are added.'
            ]
        }
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, indent=2) + '\n')
    return not report['passed']


if __name__ == '__main__':
    raise SystemExit(main())
