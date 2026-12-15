#!/usr/bin/env python3
"""Check production command cards and queued supply through the real native engine."""
import argparse
import hashlib
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_hashes():
    paths = {Path(__file__), ROOT / 'tests/native_training_queue125.cpp',
             ROOT / 'patches/native-training-queue125.patch'}
    for directory in ('native', 'native-engine', 'vendor'):
        paths.update(p for p in (ROOT / directory).rglob('*')
                     if p.is_file() and p.suffix in ('.h', '.hpp', '.c', '.cpp', '.cc', '.inc', '.ipp', '.inl'))
    return {str(p.relative_to(ROOT)): sha(p) for p in sorted(paths)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/training-queue125')
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/training-queue125.json')
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    data = args.data.resolve()
    inputs = [data / name for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    inputs.append(ROOT / 'app/src/main/assets/native/weave.scx')
    before = source_hashes()
    input_hashes = {p.name: sha(p) for p in inputs}
    steps = []

    def run(name, command):
        result = subprocess.run(list(map(str, command)), cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=600)
        log = output / (name + '.log')
        log.write_text(result.stdout)
        steps.append({'name': name, 'exitCode': result.returncode, 'logSha256': sha(log)})
        if result.returncode:
            raise RuntimeError(result.stdout[-6000:])
        return result.stdout

    obj = output / 'smacker.o'
    executable = output / 'training-queue125'
    run('compile-smacker', ['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', obj])
    run('compile-native', ['g++', '-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
                          '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                          *['-I' + str(ROOT / 'native-engine' / d) for d in ('', 'ui', 'web')],
                          ROOT / 'tests/native_training_queue125.cpp',
                          ROOT / 'native/generated/wasm_backend.cpp', obj, '-o', executable])
    log = run('production', [executable, *inputs])
    summary = next(json.loads(line[7:]) for line in log.splitlines() if line.startswith('RESULT '))
    if before != source_hashes() or input_hashes != {p.name: sha(p) for p in inputs}:
        raise RuntimeError('Native sources or input data changed during this run')
    report = {'passed': summary['passed'], 'build': 125, 'sourceSha256': before,
              'inputSha256': input_hashes, 'binarySha256': sha(executable), 'result': summary,
              'checks': [line for line in log.splitlines() if line.startswith('PASS ')], 'steps': steps,
              'scope': 'Host native command cards, hotkey/exact command dispatch, queue actions, supply/resource gates, production and save/load. Physical Android interaction is separate.'}
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')
    print(log)
    print(args.report)


if __name__ == '__main__':
    main()
