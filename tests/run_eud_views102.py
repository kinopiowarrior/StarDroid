#!/usr/bin/env python3
"""Build and verify the real image and camera data views against caller-owned assets."""
import argparse, hashlib, json, pathlib, re, subprocess, time
ROOT=pathlib.Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def sources():
 paths=[*ROOT.joinpath('native-engine').rglob('*.h'),*ROOT.joinpath('native-engine').rglob('*.cpp'),*ROOT.joinpath('native').rglob('*.h'),*ROOT.joinpath('native').rglob('*.cpp'),ROOT/'tests/native_eud_views97.cpp',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/native_eud_camera95.cpp',pathlib.Path(__file__).resolve()]
 return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def main():
 ap=argparse.ArgumentParser();ap.add_argument('--data',type=pathlib.Path,required=True);ap.add_argument('--map',type=pathlib.Path,required=True);ap.add_argument('--out',type=pathlib.Path,required=True);ap.add_argument('--exe',type=pathlib.Path);ap.add_argument('--skip-build',action='store_true');a=ap.parse_args()
 out=a.out.resolve();out.mkdir(parents=True,exist_ok=True);exe=a.exe.resolve() if a.exe else out/'native-eud-views102';before=sources();steps=[]
 inputs={str(p.resolve()):sha(p) for p in [a.map,*[a.data/x for x in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
 def run(name,cmd,timeout=900):
  start=time.monotonic();r=subprocess.run(list(map(str,cmd)),capture_output=True,text=True,timeout=timeout);(out/(name+'.log')).write_text(r.stdout+r.stderr)
  steps.append(dict(name=name,command=list(map(str,cmd)),exitCode=r.returncode,seconds=time.monotonic()-start));return r
 okay=True
 if not a.skip_build:
  okay=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']).returncode==0
  if okay:okay=run('build',['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s) for s in ('','ui','web')],ROOT/'tests/native_eud_views97.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe]).returncode==0
 binary=sha(exe) if exe.exists() else None
 result=run('views',[exe,a.data.resolve(),a.map.resolve()],120) if okay else None
 stable=before==sources() and (not binary or binary==sha(exe));unchanged=all(sha(pathlib.Path(p))==v for p,v in inputs.items());match=re.search(r'PASS (\d+) EUD views97 checks',result.stdout) if result else None
 report=dict(build=102,retainedSuiteBuild=97,passed=bool(result and result.returncode==0 and match and stable and unchanged),checks=int(match[1]) if match else 0,steps=steps,sourceSha256=before,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,inputSha256=inputs,binarySha256=binary,buildSkipped=a.skip_build)
 (out/'report.json').write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({k:report[k] for k in ('passed','checks','sourcesUnchangedDuringRun')}));return 0 if report['passed'] else 1

# Candidate102 retains prior assertions and records all transitive native inputs.
from retained_sources102 import augment_sources102
_historical_sources102=sources
def sources(*args,**kwargs):
    return augment_sources102(ROOT,_historical_sources102(*args,**kwargs),__file__)

if __name__=='__main__':raise SystemExit(main())
