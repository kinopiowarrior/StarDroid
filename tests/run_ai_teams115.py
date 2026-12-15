#!/usr/bin/env python3
"""Build/source-bind long native team AI scenarios."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, fcntl, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb')as f:
        for chunk in iter(lambda:f.read(1<<20),b''):h.update(chunk)
    return h.hexdigest()
def sources(stage):
    suffix={'.h','.hpp','.hxx','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl','.def'}
    files=[p for d in (stage,ROOT/'native',ROOT/'vendor')for p in d.rglob('*')if p.is_file()and p.suffix in suffix]
    files += [ROOT/n for n in ('tests/run_ai_teams115.py','tests/native_ai_teams115.cpp','tests/native_ums_integration89.cpp','tests/create_ai_teams115.py','tests/create_ums_fixtures89.py','scripts/rebuild_mission_mpq.py')]
    return {os.path.relpath(p,ROOT):sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile.lock');p.add_argument('--output',type=Path,default=ROOT/'build-native/ai-teams115');p.add_argument('--report',type=Path,default=ROOT/'validation/ai-teams115.json');p.add_argument('--skip-build',action='store_true');p.add_argument('--engine-dir',type=Path,default=ROOT/'native-engine');p.add_argument('--case',choices=('normal2v2','normal3v3','easy2v2','hard3v3'),action='append');a=p.parse_args()
    stage=a.engine_dir.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    subprocess.run(['python3',ROOT/'tests/create_ai_teams115.py','--output-dir',out/'fixtures'],check=True)
    exe=out/'native-ai-teams115';receipt=out/'compiled-inputs115.json';steps=[]
    def run(name,cmd,timeout=900,cwd=ROOT):
        log=out/(name+'.log');start=time.monotonic()
        with log.open('w')as f:
            try:code=subprocess.run(list(map(str,cmd)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        text=log.read_text(errors='replace');rows=[json.loads(x[7:])for x in text.splitlines()if x.startswith('RESULT ')]
        r=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),summary=rows[-1]if rows else{},log=str(log),logSha256=sha(log));print(name,code,flush=True)
        if code:print(text[-5000:],flush=True)
        return r
    commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],
      [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(stage/d)for d in ('','ui','web')],str(ROOT/'tests/native_ai_teams115.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exe)]]
    driver=sha(__file__)
    with a.compile_lock.open('a+')as lock:
        print('Waiting for canonical native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
        if driver!=sha(__file__):raise SystemExit('Driver changed while queued; restart.')
        # Source identity is captured only after acquiring the shared lock.
        before=sources(stage)
        if a.skip_build:
            old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe)and old['commands']==commands,'Stale AI teams115 binary'
        else:
            for i,cmd in enumerate(commands):
                steps.append(run('compile-'+str(i),cmd,3600))
                if steps[-1]['exitCode']:break
            built=len(steps)==len(commands)and all(s['exitCode']==0 for s in steps)
            if not built:return 1
            if before==sources(stage):receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),commands=commands),indent=2)+'\n')
            else:
                receipt.unlink(missing_ok=True)
                raise RuntimeError('Production changed during compilation; rebuild required')
    inputs={str(x.resolve()):sha(x)for x in [*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],*(out/'fixtures').glob('*.scx')]}
    cases={'normal2v2':(4,1,43200),'normal3v3':(6,1,43200),'easy2v2':(4,0,28800),'hard3v3':(6,2,28800)}
    selected=a.case or list(cases)
    def execute(name):
        count,difficulty,frames=cases[name]
        return run(name,[exe,a.data.resolve(),out/('fixtures/ai-teams115-%d.scx'%count),count,difficulty,frames],1800)
    with ThreadPoolExecutor(max_workers=2) as pool:runs=list(pool.map(execute,selected))
    after=sources(stage);unchanged=all(sha(k)==v for k,v in inputs.items());stable=before==after
    passed=stable and unchanged and all(r['exitCode']==0 and r['summary'].get('passed')is True for r in runs)
    report=dict(build=115,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceSha256=before,sourcesAfter=after,sourceUnchangedDuringRun=stable,inputSha256=inputs,callerInputsUnchangedDuringRun=unchanged,binary=str(exe),binarySha256=sha(exe),buildSkipped=a.skip_build,commands=commands,steps=steps,runs=runs,scope='Actual normal2v2/3v3 skirmishes for43200frames each and easy/hard28800frames, using stock-terrain original maps and real economy/scripts/production/combat. Local presentation elimination is suppressed for endurance sampling; no gameplay units/resources/health/orders are injected. Includes late240-frame save continuation and initial2400-frame replay parity. No physical Android or all-map playthrough claim.')
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
