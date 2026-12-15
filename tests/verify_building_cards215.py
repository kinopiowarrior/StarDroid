#!/usr/bin/env python3
"""Capture and verify the screenshot and stock building cards using local game archives."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import os
import shlex
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'tests'
CASES = ('command', 'terran', 'protoss', 'zerg')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data', required=True, type=Path,
                        help='Directory with StarDat.mpq, BrooDat.mpq and patch_rt.mpq')
    parser.add_argument('--report', type=Path, required=True)
    parser.add_argument('--stat-tbl', type=Path, help='Original rez/stat_txt.tbl for shortcut comparison')
    parser.add_argument('--java-home', type=Path, default=ROOT / '.tools/jdk-17.0.21+9')
    parser.add_argument('--json-jar', type=Path, default=ROOT / 'build-native/test-deps/json.jar')
    parser.add_argument('--jobs', type=int, choices=(1, 2, 3, 4), default=1)
    parser.add_argument('--captures', type=Path,
                        help='Optional new directory to retain the individual native card dumps')
    args = parser.parse_args()
    engine = ROOT / 'native-engine'
    if not (engine / 'web/sandbox.h').is_file():
        subprocess.run([sys.executable, ROOT / 'scripts/prepare_native.py'], cwd=ROOT, check=True)
    with tempfile.TemporaryDirectory(prefix='building-cards-') as tmp:
        work = Path(tmp)
        captures = args.captures.resolve() if args.captures else work / 'captures'
        captures.mkdir(parents=True, exist_ok=False)
        subprocess.run([sys.executable, TESTS / 'create_gameplay113.py', '--output-dir', work], check=True)
        subprocess.run([*shlex.split(os.environ.get('CC', 'cc')), '-O1', '-c', ROOT/'vendor/libsmacker/smacker.c',
                        '-o', work/'smacker.o'], check=True)
        def run_case(case):
            destination = captures / case
            destination.mkdir()
            executable = work / case
            subprocess.run([*shlex.split(os.environ.get('CXX', 'c++')), '-std=c++17', '-O0', '-g0', '-pthread',
                            *shlex.split(os.environ.get('CXXFLAGS', '')),
                            '-ffunction-sections', '-fdata-sections', '-Wl,--gc-sections',
                            '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                            '-I', ROOT/'native', '-I', engine, '-I', engine/'ui', '-I', engine/'web',
                            TESTS/f'native_{case}_cards215.cpp', ROOT/'native/generated/wasm_backend.cpp',
                            work/'smacker.o', '-o', executable], cwd=ROOT, check=True)
            env = dict(os.environ, STARDROID_CARD_DUMP=str(destination))
            # The Protoss fixture starts a melee game and needs player start locations.
            game_map = ROOT/'app/src/main/assets/native/weave.scx' if case == 'protoss' else work/'gameplay113-stopped.scx'
            subprocess.run([executable, args.data.resolve(), game_map],
                           cwd=ROOT, env=env, check=True)
            return destination
        if args.jobs == 1:
            directories = [run_case(case) for case in CASES]
        else:
            with ThreadPoolExecutor(max_workers=args.jobs) as pool:
                directories = list(pool.map(run_case, CASES))
        command = [sys.executable, TESTS/'run_command_cards215.py', '--report', args.report.resolve(),
                   '--java-home', args.java_home.resolve(), '--json-jar', args.json_jar.resolve()]
        if args.stat_tbl:
            command += ['--stat-tbl', args.stat_tbl.resolve()]
        for directory in directories:
            command += ['--cards', directory]
        subprocess.run(command, cwd=ROOT, check=True)

if __name__ == '__main__':
    main()
