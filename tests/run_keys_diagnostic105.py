#!/usr/bin/env python3
"""Reproduce Keys Movement grid offsets without changing the original map."""
from pathlib import Path
import argparse, datetime, hashlib, json, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    paths=[p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.cc','.inc','.ipp','.inl')]
    paths += [Path(__file__),ROOT/'tests/native_keys_diagnostic105.cpp',ROOT/'tests/native_ums_integration89.cpp']
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/keys105');p.add_argument('--report',type=Path,default=ROOT/'validation/keys-diagnostic105.json')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile105.lock');a=p.parse_args()
    a.compile_lock=a.compile_lock.resolve();a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    if sha(a.map)!=MAP_SHA:raise ValueError('Original map hash differs')
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-keys-diagnostic105';before=sources();steps=[]
    inputs={str(a.map.resolve()):sha(a.map),**{str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}}
    def run(name,cmd,timeout=900):
        cmd=list(map(str,cmd));started=time.monotonic()
        result=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=timeout)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr);row=dict(name=name,command=cmd,exitCode=result.returncode,passed=result.returncode==0,seconds=round(time.monotonic()-started,3),log=str(log.relative_to(ROOT)),logSha256=sha(log))
        row['branches']=[json.loads(x[7:]) for x in result.stdout.splitlines() if x.startswith('BRANCH ')]
        row['preUp']=[json.loads(x[7:]) for x in result.stdout.splitlines() if x.startswith('PRE_UP ')]
        for x in result.stdout.splitlines():
            if x.startswith('RESULT '):row['summary']=json.loads(x[7:])
        steps.append(row);print(name,result.returncode,flush=True);return result.returncode==0
    okay=run('build-smacker',['flock',a.compile_lock,'gcc','-O0','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web','-Itests','tests/native_keys_diagnostic105.cpp','native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and before==sources():
        for profile in (1,2):
            for mode in ('retained','solo','loop'):
                result=run('original-'+mode+'-'+str(profile),[exe,a.data.resolve(),a.map.resolve(),mode,profile],180)
                okay=okay and result
    else:okay=False
    stable=before==sources() and (not binary or sha(exe)==binary);unchanged=all(sha(k)==v for k,v in inputs.items())
    report=dict(build=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged,diagnosticOnly=True,mapCompatibilityPassed=False,sourceSha256=before,inputSha256=inputs,binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,steps=steps,limits=['Retained D/W mode reproduces the known multiplayer failure; solo and clean-loop movement results are separate supplemental checks.','No original trigger, map data, key meaning, engine behavior or hash is modified.','No full retail playthrough, Android or network-device validation is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
