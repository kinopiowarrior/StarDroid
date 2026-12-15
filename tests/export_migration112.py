#!/usr/bin/env python3
"""Export real schema20 saves using the delivered, unmodified test111 engine."""
from pathlib import Path
import argparse, fcntl, hashlib, json, subprocess, time, zipfile
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for name in ('baseline','archive','data','ordinary','eud','center','melee','output'):
        ap.add_argument('--'+name,type=Path,required=True)
    ap.add_argument('--compile-lock',type=Path,required=True)
    a=ap.parse_args()
    for name in vars(a):setattr(a,name,getattr(a,name).resolve())
    if sha(a.archive)!='f6c43364b9be22561616c21080080e3ac085e259e234b0e0b5ca6ab0401a6373':raise RuntimeError('Expected exact delivered111 source archive')
    with zipfile.ZipFile(a.archive) as z:
        prefix='StarDroid-1.1.1-UMS-test111/'
        snapshot=json.loads(z.read(prefix+'SOURCE-SNAPSHOT.json'))
        native=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
        for name,digest in snapshot['files'].items():
            if sha(a.baseline/name)!=digest:raise RuntimeError('Delivered111 source changed: '+name)
        for name,digest in native['preparedEngineSources'].items():
            if sha(a.baseline/name)!=digest:raise RuntimeError('Prepared111 engine changed: '+name)
    baseline_sources={str(p.relative_to(a.baseline)):sha(p) for directory in ('native','native-engine','vendor')
                      for p in (a.baseline/directory).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.cc','.inc','.ipp','.inl')}
    exporter=ROOT/'tests/native_eud_export111_for112.cpp'
    harness={str(p.relative_to(ROOT)):sha(p) for p in (exporter,Path(__file__))}
    inputs={str(p):sha(p) for p in (a.archive,a.ordinary,a.eud,a.center,a.melee,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')])}
    a.output.mkdir(parents=True,exist_ok=True);exe=a.output/'export111';steps=[]
    def run(name,command):
        command=list(map(str,command));log=a.output/(name+'.log');started=time.monotonic()
        with log.open('w') as out:r=subprocess.run(command,cwd=ROOT,stdout=out,stderr=subprocess.STDOUT)
        steps.append(dict(name=name,command=command,exitCode=r.returncode,logSha256=sha(log),seconds=round(time.monotonic()-started,3)))
        print(name,'PASS' if r.returncode==0 else 'FAIL',flush=True)
        if r.returncode:raise RuntimeError(log.read_text(errors='replace')[-6000:])
    passed=False
    try:
        a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
        lock=a.compile_lock.open('a');print('Waiting for shared native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
        run('smacker',['gcc','-O2','-c',a.baseline/'vendor/libsmacker/smacker.c','-o',a.output/'smacker.o'])
        run('compile',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
                       '-DSTARDROID_BASELINE_RUNTIME="'+str(a.baseline/'native/runtime.cpp')+'"',
                       *['-I'+str(a.baseline/'native-engine'/s) for s in ('','ui','web')],exporter,
                       a.baseline/'native/generated/wasm_backend.cpp',a.output/'smacker.o','-o',exe])
        fcntl.flock(lock,fcntl.LOCK_UN);lock.close()
        run('export',[exe,a.data,a.ordinary,a.eud,a.center,a.melee,a.output/'saves'])
        passed=True
    finally:
        stable=all(sha(a.baseline/n)==h for n,h in baseline_sources.items()) and all(sha(ROOT/n)==h for n,h in harness.items())
        unchanged=all(sha(p)==h for p,h in inputs.items())
        outputs={str(p):sha(p) for p in (a.output/'saves').glob('*') if p.is_file()}
        report=dict(testedBuild=111,targetBuild=112,passed=passed and stable and unchanged,
                    baselineSourceMatchesDeliveredArchive=True,baselineArchiveSha256=sha(a.archive),
                    baselineSources=baseline_sources,sourceSha256=harness,inputSha256=inputs,
                    sourcesUnchangedDuringRun=stable,inputsUnchangedDuringRun=unchanged,
                    binarySha256=sha(exe) if exe.exists() else None,generatedInputSha256=outputs,steps=steps,
                    purpose='Actual test111/schema20 migration fixtures; this does not claim the candidate112 reader passed.')
        (ROOT/'validation/eud-migration-export112.json').write_text(json.dumps(report,indent=2)+'\n')
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
