#!/usr/bin/env python3
"""Verify the Lurker ramp compatibility against caller-supplied exact modern metadata.

No game data or map is changed. The reference CV5/VF4 can be extracted from a
current free StarCraft installation. See docs/UMS_TERRAIN94.md for fingerprints.
"""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',required=True,type=Path)
p.add_argument('--lurker',required=True,type=Path)
p.add_argument('--reference-cv5',required=True,type=Path)
p.add_argument('--reference-vf4',required=True,type=Path)
p.add_argument('--skip-build',action='store_true')
p.add_argument('--frames',type=int,default=30000)
p.add_argument('--output',type=Path,default=ROOT/'build-native/terrain94')
p.add_argument('--report',type=Path,default=ROOT/'validation/terrain94.json')
a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def snapshot():
 files=[*list((ROOT/'native-engine').rglob('*.h')),*list((ROOT/'native').rglob('*.h')),*list((ROOT/'native').rglob('*.cpp')),ROOT/'tests/native_terrain94.cpp',ROOT/'tests/native_ums_progress94.cpp',Path(__file__),ROOT/'app/src/main/java/org/openbw/androidtest/NativeMapPreview.java']
 return {str(f.relative_to(ROOT)):sha(f) for f in sorted(files)}
before=snapshot();inputs={str(f.resolve()):sha(f.resolve()) for f in [a.lurker,a.reference_cv5,a.reference_vf4,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
commands=[];results=[]
def run(name,cmd,timeout=900,env=None):
 cmd=list(map(str,cmd));commands.append(cmd);start=time.monotonic();r=subprocess.run(cmd,cwd=ROOT,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout,env=env);(out/(name+'.log')).write_text(r.stdout);print(name,r.returncode,flush=True)
 row={'name':name,'exitCode':r.returncode,'seconds':round(time.monotonic()-start,2),'logSha256':hashlib.sha256(r.stdout.encode()).hexdigest()}
 for line in r.stdout.splitlines():
  if line.startswith('RESULT '):row['summary']=json.loads(line[7:]);print(line,flush=True)
 if r.returncode:print(r.stdout[-12000:],flush=True)
 results.append(row);return r.returncode==0
passed=True
if not a.skip_build:
 passed=run('build-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
 if passed:passed=run('build-geometry',['g++','-std=c++17','-O1','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_terrain94.cpp','-o',out/'geometry94'])
 if passed:passed=run('build-progress',['g++','-std=c++17','-O1','-g1','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_ums_progress94.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/'progress94'])
if passed:
 for name in ('geometry94','progress94'):
  f=out/name
  if not os.access(f,os.X_OK):f.chmod(f.stat().st_mode|0o111)
 passed=run('geometry',[out/'geometry94',a.data.resolve(),a.lurker.resolve(),a.reference_cv5.resolve(),a.reference_vf4.resolve()])
 if passed:
  env=dict(os.environ,TERRAIN94_CAPTURE=str(out/'lurker-path.ppm'))
  passed=run('lurker-progress',[out/'progress94',a.data.resolve(),a.lurker.resolve(),'lurker',a.frames,'verify'],env=env)
  if (out/'lurker-path.ppm').exists():
   from PIL import Image
   Image.open(out/'lurker-path.ppm').save(out/'lurker-path.png')
unchanged=before==snapshot();inputs_unchanged=all(sha(Path(f))==h for f,h in inputs.items())
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed and unchanged and inputs_unchanged,'sourceSha256':before,'sourcesUnchangedDuringRun':unchanged,'inputSha256':inputs,'inputsUnchangedDuringRun':inputs_unchanged,'commands':commands,'results':results,'binarySha256':{name:sha(out/name)for name in ('geometry94','progress94')if(out/name).exists()},'limits':['Exact collision, elevation, buildability and ramp flags for six supported Twilight pieces; not blanket support for every modern tile.','Rendering uses nearest caller-owned classic minitile recipes; not the newer artwork.','No original game files or downloaded reference graphics are bundled.','Save/replay test uses ordinary commands in the unchanged original map; bounded progression is not a winning playthrough.','Pre-fix save rejection is tested with a checksummed version-6 header fixture; no physical Android run.']}
a.report.write_text(json.dumps(report,indent=2)+'\n');raise SystemExit(0 if report['passed']else 1)
