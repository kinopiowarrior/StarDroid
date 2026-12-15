#!/usr/bin/env python3
"""Run 1.9.14 replay presentation, starting-unit and partial-install regressions."""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from run_water164 import container, dds

ROOT = Path(__file__).resolve().parents[1]


def water_fixture(target):
    tiles = target / 'hd2/tileset'
    effect = target / 'hd2/effect'
    tiles.mkdir(parents=True)
    effect.mkdir()
    (tiles / 'badlands.dds.vr4').write_bytes(container([dds(64, 64, 'terrain')]))
    (tiles / 'badlands_mask.dds.grp').write_bytes(container([dds(64, 64, 'full')]))
    (tiles / 'badlands.tmsk').write_bytes(b'KSMT' + struct.pack('<4H', 1, 1, 0, 0))
    for i in (1, 2):
        frames = [dds(64, 64, f'normal{i}', frame) for frame in range(2)]
        (effect / f'water_normal_{i}.dds.grp').write_bytes(container(frames))


def run(*args):
    completed = subprocess.run(args, cwd=ROOT, check=True, stdout=subprocess.PIPE, text=True)
    return [line for line in completed.stdout.splitlines() if line.startswith('PASS')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', required=True, type=Path, help='Directory containing the original three core MPQ files')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    ndk = ROOT / '.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
    cxx = [os.environ['CXX']] if 'CXX' in os.environ else (
        [str(ndk), '--target=x86_64-unknown-linux-gnu', '--gcc-toolchain=/usr'] if ndk.is_file() else [shutil.which('c++') or 'c++'])
    with tempfile.TemporaryDirectory(prefix='replay-import195-') as name:
        temp = Path(name)
        water_fixture(temp / 'art')
        common = ['-std=c++17', '-O0', '-g0', '-pthread', '-Wno-return-type']
        run(*cxx, *common, '-Ithird_party/casclib/src', 'native/remastered/casc_import.cpp',
            'tests/casc_partial195.cpp', '-o', temp / 'partial')
        received = run(temp / 'partial', temp / 'cases', temp / 'art')
        run(*cxx, *common, '-Ithird_party/casclib/src', 'native/remastered/casc_import.cpp',
            'tests/casc_campaign_locales193.cpp', '-o', temp / 'locales')
        received += run(temp / 'locales', temp / 'locale-cases')
        run(sys.executable, 'tests/create_ums_fixtures89.py', '--output-dir', temp / 'maps')
        run(sys.executable, 'tests/create_replay_presentation195.py', temp / 'center.scx')
        run('cc', '-O0', '-c', 'vendor/libsmacker/smacker.c', '-o', temp / 'smacker.o')
        run(*cxx, *common, '-w', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
            '-Itests', '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web',
            'tests/native_replay_presentation195.cpp', 'native/generated/wasm_backend.cpp',
            temp / 'smacker.o', '-o', temp / 'replay')
        received += run(temp / 'replay', args.core.resolve(), temp / 'maps/ums89-settings.scx', temp / 'center.scx')
    report = {'version': '1.9.14', 'items': [21, 23, 25], 'passed': True, 'results': received,
              'coverage': 'Native release paths with original Classic data, generated scenarios, simulated CASC directory entries and generated HD textures. No physical Android or partial retail CASC image used.'}
    assert len(received) >= 7, received
    if args.report:
        args.report.write_text(json.dumps(report, indent=2) + '\n')
    print('\n'.join(received))


if __name__ == '__main__':
    main()
