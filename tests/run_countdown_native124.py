#!/usr/bin/env python3
"""Check the native timer bridge and original Zerg 4 expiration trigger."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ARCHIVES = ('stardat', 'broodat', 'patch', 'starcraft')
CPP_SUFFIXES = {'.c', '.cc', '.cpp', '.h', '.hpp', '.ipp', '.inl', '.inc'}


def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as file:
        for block in iter(lambda: file.read(1024 * 1024), b''):
            digest.update(block)
    return digest.hexdigest()


def source_hashes():
    files = [path for folder in ('native', 'native-engine', 'vendor/libsmacker')
             for path in (ROOT / folder).rglob('*') if path.is_file() and path.suffix in CPP_SUFFIXES]
    files.extend([Path(__file__).resolve(), ROOT / 'tests/native_countdown124.cpp'])
    return {path.relative_to(ROOT).as_posix(): sha(path) for path in sorted(files)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ARCHIVES:
        parser.add_argument('--' + name, required=True, type=Path)
    parser.add_argument('--output', type=Path, default=ROOT / 'build-native/countdown124-native')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    archives = {name: getattr(args, name).resolve() for name in ARCHIVES}
    if not (ROOT / 'native-engine/web/campaign.h').is_file():
        parser.error('Run scripts/prepare_native.py before building the native harness')
    source = source_hashes()
    inputs = {name: sha(path) for name, path in archives.items()}
    cc, cxx = os.environ.get('CC', 'gcc'), os.environ.get('CXX', 'g++')
    compilers = {tool: subprocess.check_output([tool, '--version'], text=True).splitlines()[0]
                 for tool in (cc, cxx)}
    steps = []

    def run(label, command):
        result = subprocess.run(command, capture_output=True, text=True, errors='replace', timeout=420)
        steps.append({'step': label, 'exitCode': result.returncode})
        if result.returncode:
            raise RuntimeError(f'{label} failed:\n{result.stderr[-4000:]}\n{result.stdout[-2000:]}')
        return result.stdout.splitlines()

    obj = out / 'smacker.o'
    exe = out / 'countdown'
    run('compile-smacker', [cc, '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', obj])
    flags = ['-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
             '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
    includes = ['-I' + str(ROOT / folder) for folder in ('native', 'native-engine',
                                                         'native-engine/ui', 'native-engine/web')]
    run('compile-native-timer', [cxx, *flags, *includes, ROOT / 'tests/native_countdown124.cpp',
                                 ROOT / 'native/generated/wasm_backend.cpp', obj, '-o', exe])
    lines = run('original-mission', [exe, *archives.values()])
    samples = [line for line in lines if line.startswith('SAMPLE ')]
    if 'PASS original Zerg 4 hatch and timer restart' not in lines:
        raise RuntimeError('Missing mission success result')
    if source != source_hashes() or inputs != {name: sha(path) for name, path in archives.items()}:
        raise RuntimeError('Source or input changed during validation')
    report = {'passed': True, 'sourceSha256': source, 'archiveSha256': inputs, 'compiler': compilers,
              'steps': steps, 'samples': samples, 'originalMission': 'Agent of the Swarm',
              'hatchTriggered': True, 'timerRestarted': True, 'sourcesAndInputsUnchanged': True}
    (out / 'verified.json').write_text(json.dumps(report, indent=2) + '\n')
    print('\n'.join(samples + [f'PASS {out / "verified.json"}']))


if __name__ == '__main__':
    main()
