#!/usr/bin/env python3
"""Trace the remaining Keys path/grid boundary without claiming map compatibility."""
from pathlib import Path
import argparse, datetime, hashlib, json, subprocess, time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='682f358f8b1426780d02f60b86bf741a783d4242844ad3d0d2e400cdd5c94813'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    paths=[p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.cpp','.c','.cc','.inc','.ipp','.inl')]
    paths += [Path(__file__),ROOT/'tests/native_keys_trace106.cpp',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/inspect_keys_reference106.py',ROOT/'tests/eud_keys106_reference.json']
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/keys106-trace');p.add_argument('--report',type=Path,default=ROOT/'validation/keys-trace106.json')
    p.add_argument('--compile-lock',type=Path,default=ROOT/'build-native/compile106.lock');a=p.parse_args()
    a.compile_lock=a.compile_lock.resolve();a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
    if sha(a.map)!=MAP_SHA:raise ValueError('Original map hash differs')
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-keys-trace106';before=sources();steps=[]
    inputs={str(a.map.resolve()):sha(a.map),**{str((a.data/n).resolve()):sha(a.data/n) for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}}
    def run(name,cmd,timeout=900):
        cmd=list(map(str,cmd));started=time.monotonic()
        result=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=timeout)
        log=out/(name+'.log');log.write_text(result.stdout+result.stderr);row=dict(name=name,command=cmd,exitCode=result.returncode,passed=result.returncode==0,seconds=round(time.monotonic()-started,3),log=str(log.relative_to(ROOT)),logSha256=sha(log))
        row['branches']=[json.loads(x[7:]) for x in result.stdout.splitlines() if x.startswith('BRANCH ')]
        row['observations']=[json.loads(x.split(' ',1)[1]) for x in result.stdout.splitlines() if x.startswith(('PATH_SHORTENED ','PATH_BOUNDARY ','COLLISION ','UP_PATH ','ORIGINAL_RESET '))]
        for x in result.stdout.splitlines():
            if x.startswith('RESULT '):row['summary']=json.loads(x[7:])
        if name.startswith('original-'):
            summary=row.get('summary',{});row['passed']=row['passed'] and summary.get('diagnosticPassed') is True and summary.get('engineVersion')==106
            if '-retained-' in name:row['passed']=row['passed'] and summary.get('mapCompatibilityPassed') is False and summary.get('authoredUpMoved') is False and summary.get('upwardPathExists') is True and summary.get('ordinaryUpAccepted') is True and summary.get('ordinaryUpOverridden') is True and summary.get('ordinaryUpMoved') is False and summary.get('saveFrames',0)>0 and summary.get('replayFrames',0)>0
            else:row['passed']=row['passed'] and summary.get('allFourDirections') is True
        steps.append(row);print(name,result.returncode,flush=True);return row['passed']
    okay=run('build-smacker',['flock',a.compile_lock,'gcc','-O0','-c','vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
    if okay:okay=run('build-native',['flock',a.compile_lock,'g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-Inative-engine','-Inative-engine/ui','-Inative-engine/web','-Itests','tests/native_keys_trace106.cpp','native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    binary=sha(exe) if exe.exists() else None
    if okay and before==sources():
        for profile in (1,2):
            for mode in ('retained','solo','loop'):
                result=run('original-'+mode+'-'+str(profile),[exe,a.data.resolve(),a.map.resolve(),profile,mode],180)
                okay=okay and result
    else:okay=False
    stable=before==sources() and (not binary or sha(exe)==binary);unchanged=all(sha(k)==v for k,v in inputs.items())
    report=dict(build=106,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged,diagnosticOnly=True,mapCompatibilityPassed=False,sourceSha256=before,inputSha256=inputs,binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,steps=steps,limits=['Retained D/W still fails authored upward movement. Ordinary upward Move from the same origin is accepted then overridden by original Always Order; a read-only upward path query, solo D/W/A/S and clean multiplayer A/W/D/S remain separate controls.','No original trigger, map data, key meaning, engine behavior or hash is modified.','Static retail witnesses are independently checked by inspect_keys_reference106.py; no retail execution, Android or network-device validation is implied.'])
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
