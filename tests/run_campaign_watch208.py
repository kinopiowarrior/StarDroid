#!/usr/bin/env python3
"""Run the stock campaign takeover regression with caller-owned game data."""
import argparse
import os
import shlex
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--data', required=True, type=Path, help='Directory with the three core MPQs')
parser.add_argument('--campaign', required=True, type=Path, help='Original BroodWar.mpq')
parser.add_argument('--save-before-dialogue', type=Path, help='Optional local diagnostic save')
parser.add_argument('--build-dir', type=Path, help='Retain the native test executable here')
args = parser.parse_args()
core = args.data.resolve()
campaign = args.campaign.resolve()
if not campaign.is_file():
    parser.error('Missing BroodWar.mpq')
with tempfile.TemporaryDirectory(prefix='stardroid-watch208-') as temp:
    stage = Path(temp)
    build = args.build_dir.resolve() if args.build_dir else stage
    build.mkdir(parents=True, exist_ok=True)
    entries = {f.name.casefold(): f for f in core.iterdir() if f.is_file()}
    for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq'):
        if name.casefold() not in entries:
            parser.error(f'Missing {name}')
        (stage / name).symlink_to(entries[name.casefold()])
    smacker = build / 'smacker.o'
    subprocess.run([os.environ.get('CC','gcc'), '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', smacker], cwd=root, check=True)
    exe = build / 'campaign-watch208'
    subprocess.run([*shlex.split(os.environ.get('CXX','g++')), '-std=c++17', '-O1', '-g0', '-ffunction-sections',
                    '-fdata-sections', '-Wl,--gc-sections', '-pthread', '-DOPENBW_ENABLE_UI',
                    '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER', '-Inative-engine', '-Inative-engine/ui',
                    '-Inative-engine/web', 'tests/native_campaign_watch208.cpp', 'native/generated/wasm_backend.cpp',
                    smacker, '-o', exe], cwd=root, check=True)
    command = [exe, stage, campaign]
    if args.save_before_dialogue:
        command.append(args.save_before_dialogue.resolve())
    subprocess.run(command, cwd=root, check=True)
