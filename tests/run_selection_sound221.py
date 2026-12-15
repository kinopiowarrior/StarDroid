"""Run against caller-owned PC archives after scripts/prepare_native.py."""
import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from create_ums_fixtures89 import chunk, mpq, scenario, unit

ROOT = Path(__file__).resolve().parents[1]


def make_fixture(path):
    base = scenario('settings')
    sections = {}
    at = 0
    while at < len(base):
        name = base[at:at + 4].decode('ascii')
        size, = struct.unpack_from('<I', base, at + 4)
        sections[name] = base[at + 8:at + 8 + size]
        at += 8 + size
    units = [(0, 0, 380, 530), (106, 0, 580, 640), (176, 11, 760, 630), (96, 1, 1100, 820)]
    for n, kind in enumerate([89, 90, 94, 95, 93, 96]):
        units.append((kind, 11, 140 + (n % 3) * 300, 180 + (n // 3) * 230))
    sections['OWNR'] = bytes([6, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7])
    sections['UNIT'] = b''.join(unit(*placement, n + 1) for n, placement in enumerate(units))
    sections['TRIG'] = b''
    path.write_bytes(mpq(b''.join(chunk(name, value) for name, value in sections.items())))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('star', type=Path)
    parser.add_argument('brood', type=Path)
    parser.add_argument('patch', type=Path)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        make_fixture(folder / 'critter.scx')
        subprocess.run(['cc', '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', folder / 'smacker.o'], cwd=ROOT, check=True)
        subprocess.run(['c++', '-std=c++17', '-O0', '-g0', '-pthread', '-ffunction-sections', '-fdata-sections',
                        '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                        '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web',
                        'tests/native_selection_sound221.cpp', 'native/generated/wasm_backend.cpp',
                        folder / 'smacker.o', '-Wl,--gc-sections', '-o', folder / 'test'], cwd=ROOT, check=True)
        subprocess.run([folder / 'test', args.star.resolve(), args.brood.resolve(), args.patch.resolve(),
                        folder / 'critter.scx'], cwd=ROOT, check=True)


if __name__ == '__main__':
    main()
