#!/usr/bin/env python3
"""Classic/BW scratch, real triggers, save continuation and exact replay."""
from pathlib import Path
import argparse, datetime, hashlib, json, re, subprocess, sys, time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
    paths=[*ROOT.joinpath('native-engine').rglob('*.h'),*ROOT.joinpath('native').rglob('*.h'),
           *ROOT.joinpath('native').rglob('*.cpp'),ROOT/'tests/native_eud_legacy97.cpp',
           ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_eud_legacy97.py',
           ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py',
           ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',
           ROOT/'native/generated/wasm_backend.cpp',Path(__file__).resolve()]
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--data',type=Path,required=True)
    ap.add_argument('--out',type=Path,required=True)
    ap.add_argument('--report',type=Path,default=ROOT/'validation/eud-legacy97.json')
    a=ap.parse_args();out=a.out.resolve();out.mkdir(parents=True,exist_ok=True)
    before=sources();inputs={str((a.data/x).resolve()):sha(a.data/x) for x in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    exe=out/'native-eud-legacy97';steps=[]
    def run(name,command,timeout=900):
        start=time.monotonic();command=list(map(str,command))
        r=subprocess.run(command,capture_output=True,text=True,timeout=timeout,cwd=out)
        log=out/(name+'.log');log.write_text(r.stdout+r.stderr)
        steps.append(dict(name=name,command=command,exitCode=r.returncode,log=str(log),logSha256=sha(log),seconds=round(time.monotonic()-start,3)))
        print(name,'PASS' if r.returncode==0 else 'FAIL',flush=True)
        if r.returncode:print((r.stdout+r.stderr)[-4000:],flush=True)
        return r
    commands=[('fixtures',[sys.executable,ROOT/'tests/create_eud_legacy97.py','--output-dir',out/'fixtures']),
        ('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']),
        ('build',['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
            *['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],ROOT/'tests/native_eud_legacy97.cpp',
            ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe]),
        ('legacy',[exe,a.data.resolve(),out/'fixtures'])]
    result=None
    for name,command in commands:
        result=run(name,command)
        if result.returncode:break
    match=re.search(r'PASS (\d+) classic and BW legacy EUD97 checks',result.stdout or '')
    stable=before==sources();unchanged=all(sha(Path(p))==h for p,h in inputs.items())
    report=dict(build=97,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        passed=bool(match and not result.returncode and stable and unchanged),checks=int(match[1]) if match else 0,
        sourceSha256=before,sourcesUnchangedDuringRun=stable,inputSha256=inputs,originalInputsUnchanged=unchanged,
        binarySha256=sha(exe) if exe.exists() else None,steps=steps,
        cases=['Classic59 SCM in classic mode','Classic59 SCM in expansion mode','BW205 SCX in expansion mode'],
        replayFramesPerCase=720,saveFrame=240,continuationFrames=480)
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','checks','sourcesUnchangedDuringRun')}))
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
