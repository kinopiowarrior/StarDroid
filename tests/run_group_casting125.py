#!/usr/bin/env python3
"""Verify selected-group energy handling through the native command card and actions."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

from run_match_options113 import sources as engine_sources

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def sources():
    result = engine_sources()
    for name in ('tests/native_group_casting125.cpp', 'tests/run_group_casting125.py',
                 'patches/native-group-casting125.patch'):
        result[name] = sha(ROOT / name)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/group-casting125.json')
    args = parser.parse_args()
    output = ROOT / 'build-native/group-casting125'
    output.mkdir(parents=True, exist_ok=True)
    fixture = output / 'casting125.scx'
    subprocess.run(['python3', str(ROOT / 'tests/create_match_options113.py'), '--output', str(fixture)], check=True)
    original_sources = sources()
    game_inputs = {name: sha(args.data / name) for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')}
    steps = []

    def run(name, command):
        result = subprocess.run([str(value) for value in command], cwd=ROOT,
                                capture_output=True, text=True, timeout=1200)
        log = output / (name + '.log')
        log.write_text(result.stdout + result.stderr)
        if result.returncode:
            raise RuntimeError(name + ' failed\n' + (result.stdout + result.stderr)[-6000:])
        checks = [line for line in result.stdout.splitlines() if line.startswith(('PASS ', 'RESULT '))]
        steps.append({'name': name, 'results': checks})
        for line in checks:
            print(line, flush=True)

    smacker = output / 'smacker.o'
    run('smacker', ['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', smacker])
    common = [os.environ.get('CXX', 'g++'), '-std=c++17', '-O0', '-g0', '-pthread',
              '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
              *['-I' + str(ROOT / 'native-engine' / directory) for directory in ('', 'ui', 'web')],
              '-I' + str(ROOT / 'tests')]
    # Retain the original casting/save/replay/peer suites. The independent
    # startup/autoharvest and larva option tests do not exercise this input change.
    retained = (ROOT / 'tests/native_match_options113.cpp').read_text()
    original_cases = 'for(auto test:{startup113,larvae113,smart113,replay113,peers113})'
    assert retained.count(original_cases) == 1
    retained_source = output / 'retained-smart113.cpp'
    retained_source.write_text(retained.replace(original_cases, 'for(auto test:{smart113,replay113,peers113})'))
    for suite, source in (('casting125', ROOT / 'tests/native_group_casting125.cpp'),
                          ('smart113', retained_source)):
        executable = output / suite
        run('compile-' + suite, [*common, source,
                                ROOT / 'native/generated/wasm_backend.cpp', smacker, '-o', executable])
        run(suite, [executable, args.data.resolve(), fixture])
    if original_sources != sources() or any(sha(args.data / name) != digest for name, digest in game_inputs.items()):
        raise RuntimeError('Sources or input archives changed during verification')
    report = {'passed': True, 'sourceSha256': original_sources, 'inputSha256': game_inputs,
              'steps': steps,
              'scope': 'Host native command-card activation, target dispatch for every stock energy spell, '
                       'classic/smart modes, low-energy rejection, mixed cloak and batteries; retained '
                       'smart-cast target and reservation rules, save/replay/peer determinism.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(args.report, flush=True)


if __name__ == '__main__':
    main()
