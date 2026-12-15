#!/usr/bin/env python3
"""Compare native fog rendering against the same engine with the previous UI header."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, shutil, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
    h=hashlib.sha256()
    with Path(path).open('rb')as f:
        for b in iter(lambda:f.read(1<<20),b''):h.update(b)
    return h.hexdigest()
def sources():
    suffix={'.h','.hpp','.hxx','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl','.def'}
    files=[p for d in ('native-engine','native','vendor')for p in (ROOT/d).rglob('*')if p.is_file()and p.suffix in suffix]
    files += [ROOT/n for n in ('tests/run_fog115.py','tests/native_fog115.cpp','tests/native_ums_integration89.cpp','tests/create_fog115.py','tests/create_ums_fixtures89.py','scripts/rebuild_mission_mpq.py','patches/native-fog115.patch')]
    return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(files))}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-ui',type=Path,required=True)
    p.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile.lock')
    p.add_argument('--output',type=Path,default=ROOT/'build-native/fog115');p.add_argument('--report',type=Path,default=ROOT/'validation/fog115.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    subprocess.run(['python3',ROOT/'tests/create_fog115.py','--output-dir',out/'fixtures'],check=True)
    steps=[];receipt=out/'compiled-inputs115.json';baseline=out/'baseline-engine'
    exes={mode:out/('native-fog115-'+mode)for mode in ('baseline','fixed')}
    def run(name,cmd,timeout=900):
        log=out/(name+'.log');start=time.monotonic()
        with log.open('w')as f:
            try:code=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        txt=log.read_text(errors='replace');rows=[json.loads(x[7:])for x in txt.splitlines()if x.startswith('RESULT ')]
        r=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),summary=rows[-1]if rows else{},log=str(log),logSha256=sha(log));print(name,code,flush=True)
        if code:print(txt[-6000:],flush=True)
        return r
    commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')]]
    for mode in ('baseline','fixed'):
        engine=baseline if mode=='baseline'else ROOT/'native-engine'
        commands.append([os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(engine/d)for d in ('','ui','web')],str(ROOT/'tests/native_fog115.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exes[mode])])
    driver=sha(__file__);baseline_sha=sha(a.baseline_ui)
    with a.compile_lock.open('a+')as lock:
        print('Waiting for native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
        if driver!=sha(__file__):raise SystemExit('Driver changed while queued; restart.')
        before=sources()
        if a.skip_build:
            old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']=={k:sha(v)for k,v in exes.items()}and old['commands']==commands and old['baselineUiSha256']==baseline_sha,'Stale fog115 binaries'
        else:
            shutil.copytree(ROOT/'native-engine',baseline,dirs_exist_ok=True)
            shutil.copyfile(a.baseline_ui,baseline/'ui/ui.h')
            for i,cmd in enumerate(commands):
                steps.append(run('compile-'+str(i),cmd,3600))
                if steps[-1]['exitCode']:return 1
            if before==sources():receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256={k:sha(v)for k,v in exes.items()},commands=commands,baselineUiSha256=baseline_sha),indent=2)+'\n')
            elif receipt.exists():receipt.unlink()
    inputs={str(x.resolve()):sha(x)for x in [a.baseline_ui,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],out/'fixtures/fog115.scx']}
    runs=[]
    for mode in ('baseline','fixed'):
        cap=out/('captures-'+mode);cap.mkdir(exist_ok=True)
        runs.append(run(mode,[exes[mode],a.data.resolve(),out/'fixtures/fog115.scx',cap,*(['baseline']if mode=='baseline'else[])]))
    after=sources();unchanged=all(sha(k)==v for k,v in inputs.items());stable=before==after
    passed=stable and unchanged and all(r['exitCode']==0 and r['summary'].get('passed')is True for r in runs)
    captures={str(p):sha(p)for p in out.glob('captures-*/*.ppm')}
    report=dict(build=115,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceSha256=before,sourcesAfter=after,sourceUnchangedDuringRun=stable,inputSha256=inputs,callerInputsUnchangedDuringRun=unchanged,binaries={k:dict(path=str(v),sha256=sha(v))for k,v in exes.items()},buildSkipped=a.skip_build,commands=commands,steps=steps,runs=runs,captureSha256=captures,scope='Actual native indexed sprite pixels and RGBA captures with original High Templar iscript, visibility transitions, player/shared vision, reveal/observer, zoom, doodads, frozen buildings, death sprites, UMS self-vision off, save/restore and simulation hash isolation. Counterfactual differs only in UI header. No physical Android device or complete match assertion.')
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
