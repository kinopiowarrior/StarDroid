#!/usr/bin/env python3
"""Exercise the authored campaign endings and six-player starts using original local MPQs."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
from create_ai_teams115 import scenario, mpq

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--core', required=True, type=Path, help='Directory with all three installed core MPQs')
parser.add_argument('--original', required=True, type=Path, help='Original StarCraft.mpq')
parser.add_argument('--brood-war', required=True, type=Path, help='Original BroodWar.mpq')
args = parser.parse_args()
with tempfile.TemporaryDirectory(prefix='stardroid-campaign210-') as tmp:
    stage = Path(tmp)
    entries = {f.name.casefold(): f.resolve() for f in args.core.iterdir() if f.is_file()}
    for name in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq'):
        if name.casefold() not in entries:
            parser.error('Missing ' + name)
        (stage / name).symlink_to(entries[name.casefold()])
    maps = [stage/'all.scx', stage/'sparse.scx']
    maps[0].write_bytes(mpq(scenario(6)))
    maps[1].write_bytes(mpq(scenario(6, [0,1,6,3,7,5])))
    smacker, exe = stage/'smacker.o', stage/'spawns'
    subprocess.run([os.environ.get('CC','gcc'), '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', smacker],
                   cwd=root, check=True)
    subprocess.run([*shlex.split(os.environ.get('CXX','g++')), '-std=c++17', '-O1', '-g0',
                    '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections', '-pthread',
                    '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                    '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web',
                    'tests/native_campaign_spawns210.cpp', 'native/generated/wasm_backend.cpp',
                    smacker, '-o', exe], cwd=root, check=True)
    subprocess.run([exe,stage,args.original.resolve(),args.brood_war.resolve(),*maps], cwd=stage, check=True)
