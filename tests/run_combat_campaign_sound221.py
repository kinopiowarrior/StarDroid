#!/usr/bin/env python3
"""Run the 1.9.40 native regressions with caller-supplied Classic archives."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

from run_selection_sound221 import make_fixture

ROOT = Path(__file__).resolve().parents[1]


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', required=True, type=Path, help='Directory containing StarDat.mpq, BrooDat.mpq, patch_rt.mpq')
    parser.add_argument('--work', required=True, type=Path, help='Directory for fixtures, binaries and logs')
    parser.add_argument('--previous', type=Path, help='Prepared 1.9.39 source tree for the save and replay migration test')
    parser.add_argument('--check', action='append', choices=('spell_parity', 'campaign_parity', 'nuclear_warning', 'sound_pan', 'selection_sound', 'previous_release'), help='Run a selected check (repeatable). Defaults to all applicable checks.')
    parser.add_argument('--report', type=Path, help='Write verification results here')
    args = parser.parse_args()
    core, work = args.core.resolve(), args.work.resolve()
    work.mkdir(exist_ok=True, parents=True)
    archives = [core / n for n in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    for archive in archives:
        if not archive.is_file():
            parser.error(f'Missing {archive.name}')
    subprocess.run([sys.executable, ROOT/'tests/create_ums_buttons111.py', '--output-dir', work], cwd=ROOT, check=True)
    selection_map = work/'selection.scx'
    make_fixture(selection_map)
    smacker = work/'smacker.o'
    subprocess.run([os.getenv('CC', 'cc'), '-O2', '-c', ROOT/'vendor/libsmacker/smacker.c', '-o', smacker], check=True)
    cpp = os.getenv('CXX', 'c++')

    def compile_test(name, source_root, binary):
        command = [cpp, '-std=c++17', '-O0', '-g0', '-pthread', '-ffunction-sections', '-fdata-sections',
                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER']
        command.extend('-I' + str(source_root/n) for n in ('tests', 'native', 'native-engine', 'native-engine/ui', 'native-engine/web'))
        command.extend([ROOT/'tests'/('native_'+name+'221.cpp'), source_root/'native/generated/wasm_backend.cpp',
                        smacker, '-Wl,--gc-sections', '-o', binary])
        subprocess.run(command, cwd=source_root, check=True)

    cases = {
        'spell_parity': [core, work/'ums111-stockcards-ordinary.scx'],
        'campaign_parity': [core],
        'nuclear_warning': [core, ROOT/'app/src/main/assets/native/weave.scx', work/'ums111-stockcards-authored.scx'],
        'sound_pan': [],
        'selection_sound': [*archives, selection_map],
    }
    if args.check and 'previous_release' in args.check and not args.previous:
        parser.error('The previous_release check requires --previous')
    if args.previous and (not args.check or 'previous_release' in args.check):
        previous = args.previous.resolve()
        binary = work/'fixture-writer'
        compile_test('previous_release', previous, binary)
        subprocess.run([binary, core, 'write', work], cwd=previous, check=True)
        cases['previous_release'] = [core, 'read', work]
    report = {'version': '1.9.40', 'build': 221, 'checks': {}}
    for name, inputs in cases.items():
        if args.check and name not in args.check:
            continue
        binary = work/name
        print(f'Building and running {name}', flush=True)
        compile_test(name, ROOT, binary)
        result = subprocess.run([binary, *inputs], cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        (work/(name+'.log')).write_text(result.stdout)
        if result.returncode:
            sys.exit(f'{name} exited with {result.returncode}\n{result.stdout}')
        findings = [line for line in result.stdout.splitlines() if line.startswith('PASS')]
        report['checks'][name] = {'status': 'pass', 'summary': findings,
                                  'testSha256': digest(ROOT/'tests'/('native_'+name+'221.cpp'))}
        for line in findings:
            print(line, flush=True)
    if args.report:
        args.report.parent.mkdir(exist_ok=True, parents=True)
        args.report.write_text(json.dumps(report, indent=2)+'\n')


if __name__ == '__main__':
    main()
