#!/usr/bin/env python3
"""Run E06/E07 using the player's three core archives and the generated flat test map."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    args = parser.parse_args()
    data = args.data.resolve()
    for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq'):
        if not (data / name).is_file():
            parser.error(f'Missing {name} in {data}')
    if not (ROOT / 'native-engine/bwgame.h').is_file():
        subprocess.run(['python3', 'scripts/prepare_native.py'], cwd=ROOT, check=True)
    cxx = os.environ.get('CXX') or shutil.which('clang++') or 'g++'
    with tempfile.TemporaryDirectory(prefix='stardroid-construction-damage-') as work:
        out = Path(work)
        subprocess.run(['python3', 'tests/create_gameplay113.py', '--output-dir', out], cwd=ROOT, check=True)
        subprocess.run(['cc', '-O0', '-c', 'vendor/libsmacker/smacker.c', '-o', out / 'smacker.o'], cwd=ROOT, check=True)
        subprocess.run([cxx, '-std=c++17', '-O0', '-g0', '-pthread', '-DOPENBW_ENABLE_UI',
                        '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER', '-Inative-engine',
                        '-Inative-engine/ui', '-Inative-engine/web', 'tests/native_construction_damage194.cpp',
                        'native/generated/wasm_backend.cpp', out / 'smacker.o', '-o', out / 'test'],
                       cwd=ROOT, check=True)
        subprocess.run([out / 'test', data, out / 'gameplay113-stopped.scx'], cwd=ROOT, check=True)


if __name__ == '__main__':
    main()
