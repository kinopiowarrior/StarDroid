#!/usr/bin/env python3
"""Validate EUD logical camera state independently of the physical viewport."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, subprocess

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--map',type=Path,required=True)
p.add_argument('--skip-build',action='store_true')
p.add_argument('--report',type=Path,default=ROOT/'validation/eud-camera95.json')
a=p.parse_args();out=ROOT/'build-native/eud-camera95';out.mkdir(parents=True,exist_ok=True)
binary=out/'native-eud-camera95';results=[]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def sources():
 files=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
        Path(__file__),ROOT/'tests/native_eud_camera95.cpp',ROOT/'tests/native_eud_maps95.cpp',ROOT/'tests/native_ums_integration89.cpp']
 return {str(f.relative_to(ROOT)):sha(f)for f in files}
def run(name,command,timeout=300):
 r=subprocess.run(list(map(str,command)),cwd=ROOT,text=True,capture_output=True,timeout=timeout)
 (out/(name+'.log')).write_text(r.stdout+r.stderr)
 results.append(dict(name=name,passed=r.returncode==0,output=(r.stdout+r.stderr).strip()))
 print(r.stdout+r.stderr,end='',flush=True)
 if r.returncode:raise RuntimeError(name+' failed')
before=sources();inputs={str(f):sha(f)for f in [a.map.resolve(),*[a.data.resolve()/n for n in ('STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq')]]};complete=False
try:
 if not a.skip_build:
  run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
  run('compile',[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-rdynamic',
      '-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
      *['-I'+str(ROOT/'native-engine'/n)for n in ('','ui','web')],ROOT/'tests/native_eud_camera95.cpp',
      ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary])
 run('camera',[binary,a.data.resolve(),a.map.resolve()]);complete=True
finally:
 stable=before==sources();input_stable=all(sha(Path(f))==digest for f,digest in inputs.items())
 report=dict(build=95,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=complete and stable and input_stable,
             complete=complete,sourcesUnchangedDuringRun=stable,sourceSha256=before,inputSha256=inputs,
             inputsUnchangedDuringRun=input_stable,buildSkipped=a.skip_build,binarySha256=sha(binary)if binary.exists()else None,
             results=results,limits=['Native host tests with controlled live location changes; original authored Larva gameplay is tested separately.',
                                    'Classic centering uses640x400 and8px alignment; no physical Android touch/zoom test.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not report['passed']:raise SystemExit(1)
