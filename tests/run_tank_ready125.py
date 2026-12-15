#!/usr/bin/env python3
"""Check tank completion audio and original Insurgent Carrier Capacity data."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    with Path(path).open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def source_hashes():
    suffixes = {'.h', '.cpp', '.c', '.inc', '.def'}
    files = [p for directory in ('native', 'native-engine', 'vendor/libsmacker')
             for p in (ROOT / directory).rglob('*') if p.is_file() and p.suffix in suffixes]
    files += [ROOT / name for name in ('tests/run_tank_ready125.py', 'tests/native_tank_ready125.cpp',
                                      'patches/native-tank-ready125.patch')]
    return {str(path.relative_to(ROOT)): digest(path) for path in sorted(set(files))}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--broodwar', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/tank-ready125')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/tank-ready125.json')
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    native = ROOT / 'native-engine'
    before = source_hashes()
    inputs = {name: digest(args.data / name) for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
    inputs['BroodWar.mpq'] = digest(args.broodwar)
    subprocess.run(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
                    '-o', output / 'smacker.o'], check=True)
    command = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O0', '-g0', '-pthread',
               '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
               '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    command += ['-I' + str(native / part) for part in ('', 'ui', 'web')]
    command += [ROOT / 'tests/native_tank_ready125.cpp', ROOT / 'native/generated/wasm_backend.cpp',
                output / 'smacker.o', '-o', output / 'test']
    subprocess.run(command, check=True)
    run = subprocess.run([output / 'test', args.data.resolve(), args.broodwar.resolve()],
                         cwd=ROOT, text=True, capture_output=True, timeout=300)
    print(run.stdout + run.stderr, end='')
    (output / 'run.log').write_text(run.stdout + run.stderr)
    run.check_returncode()
    if before != source_hashes():
        raise RuntimeError('Source changed during compile/test; rerun on final sources')
    result = next(json.loads(line[7:]) for line in run.stdout.splitlines() if line.startswith('RESULT '))
    carrier = next(json.loads(line[8:]) for line in run.stdout.splitlines() if line.startswith('CARRIER '))
    report = {'passed': result['passed'], 'sourceSha256': before, 'inputSha256': inputs,
              'result': result, 'carrier': carrier,
              'scope': 'Native siege/unsiege, completion audio, legacy save restore and original mission upgrade data. No physical device run.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
