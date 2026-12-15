#!/usr/bin/env python3
"""Build and verify schema28 EUD player-total capability metadata using original fixtures."""
import argparse
import hashlib
import json
import shlex
from pathlib import Path
import subprocess
import time

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    h = hashlib.sha256()
    with Path(path).open('rb') as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(block)
    return h.hexdigest()


def sources():
    command = [_args171.compiler, *_args171.compiler_argument, '-std=c++17',
               '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
               *('-I'+str(ROOT / p) for p in ('native-engine', 'native-engine/ui', 'native-engine/web')),
               '-MM', ROOT / 'tests/native_capability171.cpp', ROOT / 'native/generated/wasm_backend.cpp']
    dependencies = subprocess.check_output(list(map(str, command)), cwd=ROOT, text=True)
    paths = {ROOT / 'vendor/libsmacker/smacker.c'}
    for line in dependencies.replace('\\\n', ' ').splitlines():
        for name in shlex.split(line.partition(':')[2]):
            path = Path(name); paths.add((path if path.is_absolute() else ROOT / path).resolve())
    paths.update(ROOT / p for p in (
        'tests/run_capability171.py', 'tests/native_capability171.cpp', 'tests/create_capability171.py',
        'tests/native_ums_integration89.cpp', 'tests/create_eud_orders101.py',
        'tests/create_eud_vm95.py', 'tests/create_ums_fixtures89.py'))
    return {str(p.relative_to(ROOT)): sha(p) for p in sorted(paths)}


def main():
    global _args171
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/eud-capability171')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/eud-capability171.json')
    parser.add_argument('--compiler', default='g++')
    parser.add_argument('--compiler-argument', action='append', default=[])
    parser.add_argument('--optimization', choices=('0', '1', '2'), default='1')
    parser.add_argument('--skip-build', action='store_true')
    args = parser.parse_args()
    _args171 = args
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    before = sources()
    # Keep the executable basename: clang++ is a driver-mode symlink, so
    # resolving it to clang would silently omit the C++ runtime at link time.
    compiler = str(Path(args.compiler).absolute()) if '/' in args.compiler else args.compiler
    compile_config = {'compiler': compiler, 'arguments': args.compiler_argument,
                      'optimization': args.optimization}
    steps = []

    def run(name, command, timeout=1800):
        log = out / (name + '.log')
        start = time.monotonic()
        with log.open('w') as stream:
            result = subprocess.run(list(map(str, command)), cwd=ROOT,
                                    stdout=stream, stderr=subprocess.STDOUT,
                                    timeout=timeout)
        step = {'name': name, 'command': list(map(str, command)), 'exitCode': result.returncode,
                'seconds': round(time.monotonic() - start, 2),
                'log': str(log), 'logSha256': sha(log)}
        steps.append(step)
        if result.returncode:
            raise RuntimeError(f'{name} failed: {log.read_text(errors="replace")[-2500:]}')
        return log

    binary = out / 'native-eud-capability171'
    receipt = out / 'binary-sources.json'
    errors = []
    summary = {}
    try:
        run('fixtures', ['python3', ROOT / 'tests/create_eud_orders101.py',
                         '--output-dir', out / 'fixtures'])
        run('fixtures171', ['python3', ROOT / 'tests/create_capability171.py', out / 'fixtures'])
        if args.skip_build:
            expected = {'sourceSha256': before, 'compileConfig': compile_config,
                        'binarySha256': sha(binary) if binary.exists() else None}
            if not receipt.exists() or json.loads(receipt.read_text()) != expected:
                raise RuntimeError('Binary receipt differs from the current sources')
        else:
            run('compile-smacker', ['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
                                    '-o', out / 'smacker.o'])
            run('compile-native', [compiler, *args.compiler_argument,
                                   '-std=c++17', '-O' + args.optimization, '-g0', '-rdynamic', '-pthread',
                                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                                   '-I', ROOT / 'native-engine', '-I', ROOT / 'native-engine/ui',
                                   '-I', ROOT / 'native-engine/web',
                                   ROOT / 'tests/native_capability171.cpp',
                                   ROOT / 'native/generated/wasm_backend.cpp', out / 'smacker.o',
                                   '-o', binary])
            if sources() != before:
                raise RuntimeError('Sources changed during compilation; rebuild the test')
            receipt.write_text(json.dumps({'sourceSha256': before,
                                           'compileConfig': compile_config,
                                           'binarySha256': sha(binary)}, indent=2) + '\n')
        log = run('runtime', [binary, args.data.resolve(), out / 'fixtures'])
        rows = [json.loads(line[7:]) for line in log.read_text().splitlines()
                if line.startswith('RESULT ')]
        if len(rows) != 1 or rows[0].get('passed') is not True:
            raise RuntimeError('Missing successful runtime summary')
        summary = rows[0]
        if sources() != before:
            raise RuntimeError('Sources changed during validation')
    except (OSError, RuntimeError, subprocess.TimeoutExpired) as error:
        errors.append(str(error))
    inputs = {str((args.data / name).resolve()): sha(args.data / name)
              for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
    report = {'build': 171, 'passed': not errors, 'schema': 28, 'summary': summary,
              'sourceSha256': before, 'compileConfig': compile_config,
              'inputSha256': inputs, 'steps': steps,
              'binarySha256': sha(binary) if binary.exists() else None,
              'errors': errors,
              'limits': ['Host-native simulation and serialization; no Android device execution.',
                         'Genuine169 save/replay parity is covered by the separate compatibility171 suite.']}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(json.dumps({'passed': not errors, 'report': str(args.report), 'errors': errors}))
    return bool(errors)


if __name__ == '__main__':
    raise SystemExit(main())
