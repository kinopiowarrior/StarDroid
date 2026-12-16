#!/usr/bin/env python3
"""Verify supply counters and Radio Free Zerg using local Classic archives."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / 'app/src/main/java/org/openbw/androidtest'


def run(*command):
    subprocess.run(list(map(str, command)), check=True, cwd=ROOT)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path, help='Directory with the three core archives and BroodWar.mpq')
    parser.add_argument('--json-jar', type=Path, default=ROOT / 'build-native/json-20240303.jar')
    args = parser.parse_args()
    jar = args.json_jar.resolve()
    files = {p.name.lower(): p.resolve() for p in args.data.iterdir() if p.is_file()}
    if not jar.is_file():
        parser.error('Supply org.json with --json-jar')
    with tempfile.TemporaryDirectory(prefix='cheats262-') as temp:
        out = Path(temp)
        for name in ('STARDAT.MPQ', 'BROODAT.MPQ', 'patch_rt.mpq', 'BroodWar.mpq'):
            if name.lower() not in files:
                parser.error('Missing ' + name)
            (out / name).symlink_to(files[name.lower()])
        classes = ('NativeData', 'MusicData', 'NearbyProtocol', 'NativeMapArchive', 'MissionBundle', 'CampaignCatalog')
        run('javac', '--release', '8', '-cp', jar, '-d', out, *(APP/(c+'.java') for c in classes),
            'tests/RadioImport262.java')
        run('java', '-cp', str(out)+os.pathsep+str(jar), 'org.openbw.androidtest.RadioImport262',
            out/'BroodWar.mpq', out/'music')
        cxx = shlex.split(os.getenv('CXX', 'g++'))
        flags = ['-std=c++17', '-O0', '-g0', '-pthread', '-ffunction-sections', '-fdata-sections',
                 '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                 '-Itests', '-Inative', '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web']
        run(*shlex.split(os.getenv('CC', 'cc')), '-O2', '-c', 'vendor/libsmacker/smacker.c', '-o', out/'smacker.o')
        run(*cxx, *flags, '-c', 'native/generated/wasm_backend.cpp', '-o', out/'backend.o')
        for name, data in [('native_supply262', out), ('native_radio262', out/'music'), ('retail_hud224', out)]:
            run(*cxx, *flags, 'tests/'+name+'.cpp', out/'backend.o', out/'smacker.o',
                '-Wl,--gc-sections', '-o', out/name)
            run(out/name, data)


if __name__ == '__main__':
    main()
