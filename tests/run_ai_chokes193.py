#!/usr/bin/env python3
"""Exercise Original skirmish and mixed AI movement with imported core/Brood War data."""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--data', type=Path, required=True)
args = parser.parse_args()
data = args.data.resolve()
for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq', 'BroodWar.mpq'):
    if not (data / name).is_file():
        parser.error(f'Missing {data / name}')

with tempfile.TemporaryDirectory(prefix='stardroid-ai-') as work:
    stage = Path(work)
    subprocess.run([sys.executable, 'tests/create_ai_teams115.py', '--output-dir', stage], cwd=root, check=True)
    alias = stage / 'app/src/main/assets/native/weave.scx'
    alias.parent.mkdir(parents=True)
    alias.symlink_to(stage / 'ai-teams115-4.scx')
    smacker = stage / 'smacker.o'
    subprocess.run([os.environ.get('CC','gcc'), '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', smacker], cwd=root, check=True)
    compiler = os.environ.get('CXX', 'g++')
    flags = ['-std=c++17', '-O0', '-g0', '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
             '-pthread', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
             '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web']
    subprocess.run([compiler, *flags, 'tests/native_ai_chokes193.cpp', 'native/generated/wasm_backend.cpp',
                    smacker, '-o', stage / 'ai'], cwd=root, check=True)
    subprocess.run([stage / 'ai', data], cwd=stage, check=True)
