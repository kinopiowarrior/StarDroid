"""Verify the build 222 parity fixes using legally installed game data."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from retail_voices222 import make_fixture

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'tests'


def run(command, cwd=ROOT):
    result = subprocess.run(command, cwd=cwd, text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT)
    if result.returncode:
        print(result.stdout, file=sys.stderr, flush=True)
        result.check_returncode()
    return result.stdout.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--previous', type=Path, help='Prepared normal 1.9.40 source')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    core, work = args.core.resolve(), args.work.resolve()
    archives = [core / n for n in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    if not all(p.is_file() for p in archives):
        parser.error('The three core archives must be in --core')
    work.mkdir(parents=True, exist_ok=True)
    make_fixture(work / 'voices.scx')
    run([sys.executable, TESTS / 'create_eud_text_refresh96.py', '--output-dir', work])
    smacker = work / 'smacker.o'
    run([os.environ.get('CC','cc'), '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c', '-o', smacker])
    def compile_test(name, tree, executable, flags=()):
        includes = ['-I'+str(tree / n) for n in ('tests','native','native-engine','native-engine/ui','native-engine/web')]
        run([os.environ.get('CXX','c++'), '-std=c++17', '-O0', '-g0', '-pthread',
             '-ffunction-sections', '-fdata-sections', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE',
             '-DOPENBW_NO_SDL_MIXER', *includes, *flags, TESTS / ('retail_'+name+'222.cpp'),
             tree / 'native/generated/wasm_backend.cpp', smacker, '-Wl,--gc-sections', '-o', executable], tree)
    cases = {'combat': [core, ROOT / 'app/src/main/assets/native/weave.scx'], 'ai':[core],
             'triggers':[core], 'audio':[], 'voices':[*archives,work / 'voices.scx'],
             'briefing':[core, work / 'eud96-text-refresh.scx']}
    if args.previous:
        previous = args.previous.resolve()
        writer = work / 'write221'
        compile_test('compat', previous, writer)
        run([writer, core, 'write', work], previous)
        cases['compat'] = [core, 'read', work]
    results = {}
    for name, inputs in cases.items():
        executable = work / ('retail_'+name)
        compile_test(name, ROOT, executable, ['-DEXPECT_RULES222'] if name=='compat' else [])
        results[name] = run([executable,*inputs])
        print(results[name].splitlines()[-1], flush=True)
    java = Path(os.environ.get('JAVA_HOME', ROOT / '.tools/jdk-17.0.21+9'))
    src = ROOT / 'app/src/main/java/org/openbw/androidtest'
    jar = ROOT / 'build-native/test-deps/json.jar'
    classes = work / 'classes'
    classes.mkdir(exist_ok=True)
    run([java / 'bin/javac','--release','8','-encoding','UTF-8','-cp',jar,'-d',classes,
         *[src / (n+'.java') for n in ('NativeCampaign','NativeMapInfo','NativeScenarioText','MapExpansion116','GameLanguage')],
         TESTS / 'PausedTransmission219Test.java',TESTS / 'retail_briefing222.java'])
    for name in ('retail_briefing222','PausedTransmission219Test'):
        results[name] = run([java / 'bin/java','-cp',str(classes)+os.pathsep+str(jar),'org.openbw.androidtest.'+name])
        print(results[name].splitlines()[-1],flush=True)
    if args.report:
        args.report.write_text(json.dumps({'version':'1.9.41','build':222,'checks':results},indent=2)+'\n')


if __name__=='__main__':
    main()
