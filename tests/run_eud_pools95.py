#!/usr/bin/env python3
"""Build and test exact historical EUD replacement pools, saves, replay and rendering."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    p=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
       Path(__file__),*[ROOT/'tests'/n for n in ('native_eud_pools95.cpp','eud_pools_render95.inc','eud_pool_save_guards95.inc','create_eud_pools95.py','create_eud_unit95.py','create_ums_fixtures89.py','native_ums_integration89.cpp')]]
    return {str(f.relative_to(ROOT)):sha(f)for f in p}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud95-pools');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-pools95.json');a=p.parse_args()
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-eud-pools95';before=sources();results=[];complete=False;failure=None
    inputs={str(a.data.resolve()/n):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
    def run(name,command):
        command=list(map(str,command));r=subprocess.run(command,cwd=ROOT,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=900)
        log=out/(name+'.log');log.write_text(r.stdout);results.append(dict(name=name,command=command,passed=r.returncode==0,exitCode=r.returncode,log=str(log),logSha256=sha(log),summary=[l for l in r.stdout.splitlines()if l.startswith(('PASS','FAIL'))]));print(('PASS 'if r.returncode==0 else'FAIL ')+name,flush=True)
        if r.returncode:raise RuntimeError(r.stdout[-6000:])
    try:
        run('fixture',[sys.executable,ROOT/'tests/create_eud_pools95.py','--output-dir',out/'fixtures'])
        run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-rdynamic','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_eud_pools95.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
        run('native',[exe,a.data.resolve(),out/'fixtures/eud95-pools.scx',out/'fixtures/eud95-pools-legacy.scx']);complete=True
    except Exception as exc:failure=str(exc)
    stable=before==sources();unchanged=all(sha(p)==v for p,v in inputs.items());report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and stable and unchanged,complete=complete,failure=failure,sourceSha256=before,sourceUnchangedDuringRun=stable,inputSha256=inputs,inputsUnchangedDuringRun=unchanged,results=results,binarySha256=sha(exe)if exe.exists()else None,limits=['Original CC0 authored fixture with caller-owned game data; no physical Android test.','Only the exact four validated historical layouts are accepted; arbitrary pool sizes and object mutations remain unsupported.','Original order slots use portable virtual addresses; no unverified original process address is assumed.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    if failure:print(failure,file=sys.stderr)
    return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
