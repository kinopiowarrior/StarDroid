#!/usr/bin/env python3
"""Reproduce the 1.5.2 hatch defeat and verify the correction on the original mission."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]
HARNESS = ROOT / 'tests/native_chrysalis123.cpp'
HELPER = ROOT / 'tests/chrysalis_replay123.h'
MAP = ROOT / 'app/src/main/assets/native/weave.scx'


def sha(path):
    with path.open('rb') as file:
        digest = hashlib.sha256()
        for block in iter(lambda: file.read(1024 * 1024), b''):
            digest.update(block)
        return digest.hexdigest()


def bind(root):
    paths = [path for folder in ('native', 'native-engine', 'vendor')
             for path in (root / folder).rglob('*')
             if path.is_file() and path.suffix in {'.cpp', '.c', '.h', '.hpp'}]
    paths += [root / 'scripts/prepare_native.py', *sorted((root / 'patches').glob('*.patch'))]
    return {str(path.relative_to(root)): sha(path) for path in sorted(paths)}


def run(command, label, steps):
    start = time.monotonic()
    completed = subprocess.run([str(x) for x in command], capture_output=True, text=True,
                               errors='replace', timeout=420)
    # Game audio/loading logs may contain local paths or localized asset text.
    output = [line for line in completed.stdout.splitlines()
              if line.startswith(('PASS ', 'RESULT ', 'Scripted kill'))]
    steps.append({'step': label, 'exit_code': completed.returncode,
                  'seconds': round(time.monotonic() - start, 2), 'output': output})
    if completed.returncode:
        raise RuntimeError(f'{label} failed:\n{completed.stderr[-4000:]}\n' + '\n'.join(output))
    for line in output:
        print(line, flush=True)
    return output


def build(source, out, compiler, steps):
    out.mkdir(exist_ok=True, parents=True)
    run(['gcc', '-O2', '-c', source / 'vendor/libsmacker/smacker.c', '-o', out / 'smacker.o'],
        'compile smacker ' + out.name, steps)
    executable = out / 'chrysalis'
    run([compiler, '-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
         '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
         *['-I' + str(source / path) for path in ('native', 'native-engine',
                                                  'native-engine/ui', 'native-engine/web')],
         HARNESS, source / 'native/generated/wasm_backend.cpp', out / 'smacker.o',
         '-o', executable], 'compile harness ' + out.name, steps)
    return executable


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--baseline', type=Path, required=True,
                        help='Prepared exact StarDroid 1.5.2 release source')
    for name in ('stardat', 'broodat', 'patch', 'starcraft'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/chrysalis123')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/chrysalis123.json')
    args = parser.parse_args()
    old = args.baseline.resolve()
    archives = [getattr(args, name).resolve() for name in ('stardat','broodat','patch','starcraft')]
    source = bind(ROOT)
    baseline = bind(old)
    harness = [Path(__file__).resolve(), HARNESS, HELPER, MAP]
    source.update({str(path.relative_to(ROOT)): sha(path) for path in harness})
    inputs = [sha(path) for path in archives]
    snapshot = args.output.resolve() / '152-pre-hatch.save'
    steps = []
    results = {}
    for mode, root in [('baseline', old), ('fixed', ROOT)]:
        exe = build(root, args.output.resolve() / mode, os.environ.get('CXX','g++'), steps)
        output = run([exe, *archives, mode, snapshot, MAP], 'mission and replay ' + mode, steps)
        results[mode] = json.loads(next(line[7:] for line in output if line.startswith('RESULT ')))
    if not results['baseline'].get('reproduced') or not results['fixed'].get('passed'):
        raise RuntimeError('Did not reproduce and then resolve the hatch defeat')
    if baseline != bind(old) or any(sha(ROOT / name) != checksum for name, checksum in source.items()):
        raise RuntimeError('Sources changed during validation')
    if inputs != [sha(path) for path in archives]:
        raise RuntimeError('Archive changed during validation')

    report = {
        'version':'1.5.3', 'build':123, 'passed':True, 'mission':'Agent of the Swarm',
        'scope':'Original campaign trigger list and runtime. Shortens initial ten-minute defense to 31 seconds after the opening. The 30-second warning, hatch, transmissions, waits, mission objectives and result actions run normally. Control cases kill the protected unit or command center directly.',
        'device':'Host native simulation. Physical Android device testing is separate.',
        'results':results, 'steps':steps, 'sourceSha256':source,
        'baselineSourceDifferences':{name:checksum for name,checksum in baseline.items()
                                     if source.get(name) != checksum},
        'archiveSha256':dict(zip(('stardat','broodat','patch','starcraft'), inputs)),
        'baselineSnapshotSha256':sha(snapshot), 'baselineReplaySha256':sha(Path(str(snapshot) + '.rep'))
    }
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report, flush=True)


if __name__ == '__main__':
    main()
