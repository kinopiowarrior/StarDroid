#!/usr/bin/env python3
"""Exercise unchanged user EUD maps, retaining failures as failures.

Input archives are supplied by the caller and never shipped with the source.
Smoke checks execute compiled payloads, require actual live unit creation,
verify native save continuation and compare every recorded replay frame.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, hashlib, json, os, subprocess, time

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'tests/eud_maps105_sources.json'

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def sources():
    suffixes={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    paths = sorted(p for directory in ('native-engine','native','vendor')
                   for p in (ROOT/directory).rglob('*') if p.is_file() and p.suffix in suffixes)
    paths += [Path(__file__), MANIFEST, ROOT/'tests/native_eud_maps105.cpp', ROOT/'tests/native_eud_controls105.h', ROOT/'tests/native_ums_integration89.cpp']
    return {str(p.relative_to(ROOT)): sha(p) for p in paths}

TIMING_PROFILES = {'legacy':0,'classic':1,'modern':2}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data', type=Path, required=True)
    p.add_argument('--maps', type=Path, required=True)
    p.add_argument('--output', type=Path, default=ROOT/'build-native/eud-maps105')
    p.add_argument('--report', type=Path, default=ROOT/'validation/eud-maps105.json')
    p.add_argument('--frames', type=int, default=6000)
    p.add_argument('--viewpoint-frames', type=int, default=1200)
    p.add_argument('--timeout', type=int, default=600)
    p.add_argument('--jobs', type=int, choices=(1,2,3,4), default=1, help='Independent native map processes (1-4)')
    p.add_argument('--only', action='append', default=[], help='Exact original map basenames')
    p.add_argument('--modes', nargs='+', choices=['smoke','solo','probe','viewpoints'], default=['smoke','solo','viewpoints'])
    p.add_argument('--skip-build', action='store_true')
    p.add_argument('--build-only', action='store_true')
    p.add_argument('--exe', type=Path)
    p.add_argument('--timing-profile',choices=TIMING_PROFILES,default='classic')
    p.add_argument('--provider-rate',type=int,choices=(8,10,12,14,16,20,24),default=24)
    p.add_argument('--optimization',choices=('O1','O2'),default='O2')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile105.lock')
    a = p.parse_args()
    a.compile_lock=a.compile_lock.resolve();a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    out = a.output.resolve(); out.mkdir(parents=True, exist_ok=True)
    exe = a.exe.resolve() if a.exe else out/'native-eud-maps105'
    manifest = json.loads(MANIFEST.read_text())
    unknown=set(a.only)-{x['filename'] for x in manifest}
    if unknown: raise ValueError('Unknown original filenames: '+str(sorted(unknown)))
    selected = [x for x in manifest if not a.only or x['filename'] in a.only]
    if not selected: raise ValueError('No matching original map')
    inputs = {}
    for row in selected:
        path = (a.maps/row['filename']).resolve()
        if sha(path) != row['sha256']: raise ValueError('Original map hash differs: '+str(path))
        inputs[str(path)] = row['sha256']
    for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq'):
        path = (a.data/name).resolve(); inputs[str(path)] = sha(path)
    before = sources(); commands = []; steps = []; rows = []

    def launch(name, command, timeout, workdir=None):
        command = list(map(str, command)); commands.append(command); started = time.monotonic()
        if workdir is not None: workdir.mkdir(parents=True,exist_ok=True)
        env = dict(os.environ, STARDROID_EUD_DUMP96=str(out/name),STARDROID_EUD_DUMP_SUCCESS96='1')
        log = out/(name+'.log')
        with log.open('w') as output:
            try:
                code = subprocess.run(command, cwd=workdir or ROOT, env=env, stdout=output,
                                      stderr=subprocess.STDOUT, timeout=timeout).returncode
            except subprocess.TimeoutExpired:
                code = -1; output.write('\nTIMEOUT\n')
        text = log.read_text(encoding='utf-8',errors='replace')
        row = dict(name=name, exitCode=code, passed=code==0, seconds=round(time.monotonic()-started,3), log=str(log), logSha256=sha(log))
        summaries = [json.loads(line[7:]) for line in text.splitlines() if line.startswith('RESULT ')]
        if summaries: row['summaries'] = summaries
        if code: row['failure'] = text[-6000:]
        steps.append(row); print(name, 'PASS' if code==0 else 'FAIL', row['seconds'], flush=True)
        if code: print(text[-2000:], flush=True)
        return row

    built = True
    build_receipt = exe.with_suffix(exe.suffix+'.sources.json')
    if a.skip_build:
        if not exe.is_file() or not build_receipt.is_file():
            raise ValueError('Skip-build requires the executable and its verified source receipt')
        receipt = json.loads(build_receipt.read_text())
        if receipt.get('sourceSha256') != before or receipt.get('binarySha256') != sha(exe) or receipt.get('optimization') != a.optimization:
            raise ValueError('Skip-build executable differs from current sources; rebuild it')
    if not a.skip_build:
        built = launch('build-smacker',['flock',a.compile_lock,'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],2400)['passed']
        if built:
            built = launch('build-native',['flock',a.compile_lock,'g++','-std=c++17','-'+a.optimization,'-g1','-rdynamic','-pthread',
                '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                *['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')], ROOT/'tests/native_eud_maps105.cpp',
                ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600)['passed']
        if built:
            if before != sources():
                built = False
                print('Sources changed while compiling; candidate is not admitted for a map run',flush=True)
            else:
                build_receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),optimization=a.optimization),indent=2)+'\n')
    binary = sha(exe) if exe.exists() else None
    if built and not a.build_only:
        exe.chmod(exe.stat().st_mode | 0o111)
        def run_map(index_item):
            index,item=index_item
            runs = []
            for mode in a.modes:
                frames = a.viewpoint_frames if mode=='viewpoints' else a.frames
                name='map%d-%s'%(index,mode)
                runs.append(launch(name,[exe,a.data.resolve(),(a.maps/item['filename']).resolve(),mode,frames,-1,TIMING_PROFILES[a.timing_profile],a.provider_rate],a.timeout,out/(name+'-cwd')))
            return dict(filename=item['filename'],mapSha256=item['sha256'],archiveSha256=item.get('archiveSha256',item['sha256']),
                             runnable=all(x['passed'] for x in runs) and 'probe' not in a.modes,
                             fullPlaythrough=False,runs=runs)
        with ThreadPoolExecutor(max_workers=a.jobs) as executor:
            rows=list(executor.map(run_map,enumerate(selected)))
    stable = before==sources() and (not binary or binary==sha(exe))
    unchanged = all(sha(path)==digest for path,digest in inputs.items())
    report = dict(build=105,testedBuild=105,timingProfile=a.timing_profile,timingProfileId=TIMING_PROFILES[a.timing_profile],providerTurnsPerSecond=a.provider_rate,optimization=a.optimization,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        complete=built and (a.build_only or len(rows)==len(selected)),passed=built and stable and unchanged and (a.build_only or (len(rows)==len(selected) and all(x['runnable'] for x in rows))),
        buildOnly=a.build_only,
        mapCount=len(selected),runnableMaps=sum(x['runnable'] for x in rows),requestedFrames=a.frames,parallelMapProcesses=a.jobs,
        sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,
        sourceSha256=before,inputSha256=inputs,binarySha256=binary,commands=commands,steps=steps,maps=rows,
        limits=['Original map archives and compiled payloads are unmodified.',
                'Potato uses its EASY chooser; Futbol selects a mode and uses burrow; God Tower uses its original Create Probe queue control. Ordinary movement and trigger responses are verified. Other peers are idle.',
                'Tests are bounded simulation checks, not completed winning playthroughs.',
                'Probe mode reports diagnosis only and never counts as map compatibility.',
                'No physical Android or two-phone radio test is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','complete','mapCount','runnableMaps','sourcesUnchangedDuringRun')}))
    return 0 if report['passed'] else 1

if __name__=='__main__': raise SystemExit(main())
