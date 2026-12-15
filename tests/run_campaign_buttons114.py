#!/usr/bin/env python3
"""Build/source-bind actual native campaign command-card availability regressions."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse, datetime, fcntl, hashlib, json, os, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb')as f:
        for chunk in iter(lambda:f.read(1<<20),b''):h.update(chunk)
    return h.hexdigest()
def sources():
    suffix={'.h','.hpp','.hxx','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl','.def'}
    files=[p for d in ('native-engine','native','vendor')for p in (ROOT/d).rglob('*')if p.is_file()and p.suffix in suffix]
    files += [ROOT/n for n in ('tests/run_campaign_buttons114.py','tests/native_campaign_buttons114.cpp','tests/native_ums_integration89.cpp','tests/create_gameplay113.py','tests/create_ums_fixtures89.py','scripts/rebuild_mission_mpq.py','patches/native-campaign-buttons114.patch')]
    return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--campaign-data',type=Path,required=True);p.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile.lock');p.add_argument('--output',type=Path,default=ROOT/'build-native/campaign-buttons114');p.add_argument('--report',type=Path,default=ROOT/'validation/campaign-buttons114.json');p.add_argument('--skip-build',action='store_true');p.add_argument('--mode',type=int,action='append');a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    subprocess.run(['python3',ROOT/'tests/create_gameplay113.py','--output-dir',out/'fixtures'],check=True)
    exe=out/'native-campaign_buttons114';receipt=out/'compiled-inputs113.json';steps=[]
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
      [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],str(ROOT/'tests/native_campaign_buttons114.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exe)]]
    driver=sha(__file__)
    with a.compile_lock.open('a+')as lock:
        print('Waiting for canonical native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
        if driver!=sha(__file__):raise SystemExit('Driver changed while queued; restart.')
        # Source identity is captured only after acquiring the shared lock.
        before=sources()
        if a.skip_build:
            old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe)and old['commands']==commands,'Stale campaign_buttons114 binary'
        else:
            for i,cmd in enumerate(commands):
                steps.append(run('compile-'+str(i),cmd,3600))
                if steps[-1]['exitCode']:break
            built=len(steps)==len(commands)and all(s['exitCode']==0 for s in steps)
            if not built:return 1
            if before==sources():receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),commands=commands),indent=2)+'\n')
            elif receipt.exists():receipt.unlink()
    inputs={str(x.resolve()):sha(x)for x in [*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],*[a.campaign_data/n for n in ('StarCraft.mpq','BroodWar.mpq')],*(out/'fixtures').glob('*.scx')]}
    runs=[run('campaign_buttons114',[exe,a.data.resolve(),out/'fixtures/gameplay113-stopped.scx',a.campaign_data.resolve()])]
    after=sources();unchanged=all(sha(k)==v for k,v in inputs.items());stable=before==after
    passed=stable and unchanged and all(r['exitCode']==0 and r['summary'].get('passed')is True for r in runs)
    report=dict(build=114,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceSha256=before,sourcesAfter=after,sourceUnchangedDuringRun=stable,inputSha256=inputs,callerInputsUnchangedDuringRun=unchanged,binary=str(exe),binarySha256=sha(exe),buildSkipped=a.skip_build,commands=commands,steps=steps,runs=runs,scope='Actual stock command cards under all64 campaign maps, plus controlled availability/grey prerequisite states and EUD/custom-card preservation. No full playthrough or physical Android device assertion.')
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
