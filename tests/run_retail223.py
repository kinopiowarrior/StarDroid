"""Run the 1.9.42 parity checks with the caller's game data and Android toolchain."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

from retail_voices222 import make_fixture

ROOT = Path(__file__).resolve().parents[1]
TESTS = ROOT / 'tests'


def run(command, cwd, name):
    result = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        print(result.stdout, file=sys.stderr, flush=True)
        result.check_returncode()
    print(name, result.stdout.strip().splitlines()[-1:] or ['OK'], flush=True)
    return result.stdout.strip()


def campaign_startup_results(output):
    catalog = json.loads((ROOT / 'app/src/main/assets/native/missions.json').read_text())
    missions = {entry['code']: entry for entry in catalog}
    expected = {(code, 600) for code in missions} | {(8, 1600), (503, 1600)}
    seen = set()
    results = []
    for line in output.splitlines():
        if not line.startswith('CHECKPOINT\t'):
            continue
        code, target, frame, clock, outcome = map(int, line.split('\t')[1:])
        checkpoint = (code, target)
        if checkpoint not in expected or checkpoint in seen or frame != target or outcome != 0:
            raise ValueError(f'Invalid campaign checkpoint: {line}')
        seen.add(checkpoint)
        entry = missions[code]
        results.append(dict(id=entry['id'], title=entry['title'], code=code, game=entry['game'],
                            requestedFrames=target, frame=frame, aiClock=clock, outcome=outcome))
    if len(missions) != 64 or len(catalog) != len(missions) or seen != expected:
        raise ValueError(f'Incomplete campaign checkpoints; missing {sorted(expected - seen)}')
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    parser.add_argument('--previous', type=Path, help='Prepared 1.9.41 source for compatibility checks')
    parser.add_argument('--legacy', type=Path, help='Prepared 1.9.40 source for compatibility checks')
    parser.add_argument('--original-cd', type=Path, help='Original campaign CD MPQ')
    parser.add_argument('--brood-war-cd', type=Path, help='Brood War campaign CD MPQ')
    parser.add_argument('--campaign-startups-only', action='store_true',
                        help='Run just the 64 stock mission starts and two longer checks. Requires both CDs.')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    core, work = args.core.resolve(), args.work.resolve()
    archives = [core / n for n in ('StarDat.mpq', 'BrooDat.mpq', 'patch_rt.mpq')]
    if not all(p.is_file() for p in archives):
        parser.error('Supply the three original core MPQs in --core')
    if args.campaign_startups_only and not (args.original_cd and args.brood_war_cd):
        parser.error('--campaign-startups-only requires --original-cd and --brood-war-cd')
    for cd in (args.original_cd, args.brood_war_cd):
        if cd and not cd.is_file():
            parser.error(f'Campaign CD archive does not exist: {cd}')
    work.mkdir(parents=True, exist_ok=True)
    smacker = work / 'smacker.o'
    run([os.environ.get('CC','cc'), '-O2', '-c', ROOT / 'vendor/libsmacker/smacker.c',
         '-o', smacker], ROOT, 'Smacker')
    cxx = os.environ.get('CXX','c++')

    def compile_test(tree, name, output, extra=()):
        includes = ['-I'+str(tree / n) for n in ('tests','native','native-engine',
                                                   'native-engine/ui','native-engine/web')]
        run([cxx, '-std=c++17','-O0','-g0','-pthread','-ffunction-sections','-fdata-sections',
             '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*extra,
             *includes, TESTS / (name+'.cpp'), tree / 'native/generated/wasm_backend.cpp',
             smacker,'-Wl,--gc-sections','-o',output],tree,name)

    logs = {}
    bw = [args.brood_war_cd.resolve()] if args.brood_war_cd else []
    cds = [args.original_cd.resolve(),*bw] if bw and args.original_cd else []
    if cds:
        name = 'retail_campaign_startups223'
        output = work / name
        compile_test(ROOT, name, output)
        logs['campaign_startups'] = campaign_startup_results(run([output, *archives, *cds], ROOT, name))
        if args.campaign_startups_only:
            report = args.report or (work / 'campaign-startups.json')
            report.write_text(json.dumps(logs, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
            print(f'Campaign checkpoints saved to {report}', flush=True)
            return
    fixture = work / 'voices.scx'
    make_fixture(fixture)
    cases = [
        ('native_combat_impacts223', [*archives,fixture]),
        ('retail_orders223', [core,ROOT / 'app/src/main/assets/native/weave.scx']),
        ('native_world_feedback223', [core]),
        ('native_visual_parity223', [core]),
        ('retail_triggers223', [core,*cds]),
        ('retail_ai223', [core,*bw]),
    ]
    for name, parameters in cases:
        output = work / name
        compile_test(ROOT,name,output)
        logs[name] = run([output,*parameters],ROOT,name)
    if args.previous or args.legacy:
        reader = work / 'compat-reader'
        compile_test(ROOT, 'retail_compat223', reader, ['-DEXPECT_RULES223'])
        for engine, source in ((222, args.previous), (221, args.legacy)):
            if not source:
                continue
            tree = source.resolve()
            fixtures = work / f'compat-{engine}'
            fixtures.mkdir(exist_ok=True)
            writer = work / f'compat-writer-{engine}'
            compile_test(tree, 'retail_compat223', writer)
            if engine == 222:
                run([writer, core, 'write', work], tree, 'Build 222 reference')
                logs['compatibility'] = run([reader, core, 'read', work], ROOT, 'Build 223 compatibility')
            run([writer, core, 'write-continued', fixtures], tree, f'Build {engine} continuation reference')
            logs[f'continuation_{engine}'] = run([reader, core, 'read-continued', fixtures], ROOT,
                                                 f'Build 223 continuation from {engine}')
    logs['audio'] = run([sys.executable,TESTS/'run_audio223.py','--data',core],ROOT,'Audio')
    logs['briefing'] = run([sys.executable, TESTS/'retail_briefing223.py',
                            '--java-home',ROOT/'.tools/jdk-17.0.21+9',
                            '--json-jar',ROOT/'build-native/test-deps/json.jar'],ROOT,'Briefing')
    if args.report:
        args.report.write_text(json.dumps(logs,indent=2)+'\n')


if __name__ == '__main__':
    main()
