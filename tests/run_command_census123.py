#!/usr/bin/env python3
"""Run real-archive Command-count checks and verify original 1.16.1 code as data."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

from inspect_eud_data99 import EXE_SHA, Image

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def verify_reference(path):
    if sha(path) != EXE_SHA:
        raise ValueError('Expected the original StarCraft 1.16.1 executable')
    image = Image(path.read_bytes())
    witnesses = [
        (0x515AA0, '20cc4200', 'Command condition dispatch'),
        (0x42CC23, 'e8782b0300', 'Command requests the global census snapshot'),
        (0x45F7B3, 'bee41d5800bf08a76800f3a5', 'Copy aggregate census'),
        (0x45F7C4, 'bee44d5800bf88516800f3a5', 'Copy completed per-unit census'),
        (0x45F7D5, 'be24235800bf487c6800f3a5', 'Copy total per-unit census'),
        (0x4C800A, '8bc7e8ffd6faff', 'Kill and Remove request pending death'),
        (0x4A08B8, '6aff8bc7e82f83feff', 'Death processing decrements census'),
    ]
    for address, encoded, label in witnesses:
        expected = bytes.fromhex(encoded)
        if image.bytes(address, len(expected)) != expected:
            raise ValueError(f'Unexpected reference instruction at {address:#x}: {label}')
    return {hex(address): label for address, _, label in witnesses}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('stardat', 'broodat', 'patch', 'reference-exe'):
        parser.add_argument('--' + name, type=Path, required=True)
    parser.add_argument('--report', type=Path, default=ROOT / 'validation/command-census123.json')
    args = parser.parse_args()
    archives = {'STARDAT.MPQ': args.stardat, 'BROODAT.MPQ': args.broodat, 'patch_rt.mpq': args.patch}
    witnesses = verify_reference(args.reference_exe)
    files = [Path(__file__).resolve(), ROOT / 'tests/native_ums_counts89.cpp',
             ROOT / 'tests/native_ums_triggers89.cpp', ROOT / 'tests/inspect_eud_data99.py',
             ROOT / 'scripts/prepare_native.py', ROOT / 'patches/native-command-census123.patch',
             ROOT / 'app/src/main/assets/native/weave.scx']
    for directory in ('native-engine', 'native', 'vendor/libsmacker'):
        files.extend(p for p in (ROOT / directory).rglob('*') if p.suffix in {'.c', '.cpp', '.h'})
    bound = {str(p.relative_to(ROOT)): sha(p) for p in sorted(files)}
    inputs = {name: sha(path) for name, path in archives.items()}
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp)
        for name, path in archives.items():
            (out / name).symlink_to(path.resolve())
        subprocess.run(['gcc', '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', out / 'smacker.o'], check=True)
        subprocess.run(['g++', '-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
                        '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                        *['-I' + str(ROOT / 'native-engine' / d) for d in ('', 'ui', 'web')],
                        ROOT / 'tests/native_ums_counts89.cpp', ROOT / 'native/generated/wasm_backend.cpp',
                        out / 'smacker.o', '-o', out / 'counts'], check=True)
        result = subprocess.run([out / 'counts', out], cwd=ROOT, capture_output=True, text=True, errors='replace')
        print(result.stdout + result.stderr, flush=True)
        result.check_returncode()
    checks = int(re.search(r'PASS (\d+) cumulative UMS count/action checks', result.stdout).group(1))
    if any(sha(ROOT / name) != digest for name, digest in bound.items()):
        raise RuntimeError('Sources changed during validation')
    if inputs != {name: sha(path) for name, path in archives.items()}:
        raise RuntimeError('Game archives changed during validation')
    report = dict(passed=True, checks=checks, sourceSha256=bound, archiveSha256=inputs,
                  referenceExeSha256=EXE_SHA, staticReferenceWitnesses=witnesses,
                  scope='Global and location Kill/Remove, same-pass cache invalidation and next-step removal, plus existing UMS count/action checks.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(report, indent=2) + '\n')


if __name__ == '__main__':
    main()
