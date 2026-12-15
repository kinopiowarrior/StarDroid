#!/usr/bin/env python3
"""Real engine AI93 placement, town construction/transfer, defenses and actual-map checks."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--map',type=Path,action='append',default=[])
p.add_argument('--frames',type=int,default=24000)
p.add_argument('--skip-build',action='store_true')
p.add_argument('--report',type=Path,default=root/'validation/ums-ai93.json')
a=p.parse_args();stage=a.engine_dir.resolve();out=root/'build-native/ums-ai93';out.mkdir(parents=True,exist_ok=True)
binary=out/'native-ums-ai93';smacker=out/'smacker.o'
def digest(path):
 h=hashlib.sha256()
 with Path(path).open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def sources():
 files=[Path(__file__).resolve(),root/'tests/native_ums_ai93.cpp',root/'tests/native_ums_integration89.cpp',root/'patches/native-ums-ai93.patch',root/'patches/native-capacity93.patch',*sorted((root/'native').rglob('*.cpp')),*sorted((root/'native').rglob('*.h')),*sorted(stage.glob('*.h')),*sorted((stage/'web').glob('*.h')),*sorted((stage/'ui').glob('*.h'))]
 return {os.path.relpath(f,root):digest(f) for f in files}
inputs=[a.data/n for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']]+[root/'app/src/main/assets/native/weave.scx']+[m.resolve() for m in a.map]
input_hashes={str(f):digest(f) for f in inputs};before=sources()
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
 [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_ai93.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
if not a.skip_build:
 for command in commands:subprocess.run(command,cwd=root,check=True)
runs=[]
def run(args,keep=False):
 env=dict(os.environ)
 if keep:env['UMS90_KEEP_HUMANS']='1'
 result=subprocess.run([str(binary),str(a.data.resolve()),*map(str,args)],cwd=root,env=env,capture_output=True,text=True,timeout=600)
 print(result.stdout+result.stderr,end='',flush=True)
 runs.append({'arguments':list(map(str,args)),'keepHumanSlots':keep,'exitCode':result.returncode,'stdout':result.stdout,'stderr':result.stderr})
run([root/'app/src/main/assets/native/weave.scx'])
for path in a.map:run([path.resolve(),'corpus',a.frames],path.name.startswith('7y6htx6D-'))
after=sources();after_inputs={str(f):digest(f) for f in inputs}
passed=all(r['exitCode']==0 for r in runs) and before==after and input_hashes==after_inputs
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':input_hashes==after_inputs,'scope':'Real runtime bytecode3/4/5/9/59/67; distinct compact/perimeter legal colony orders; paid expansion depot/wait/worker transfer all three races; complete world continuation including extra towns/placement/thread identity; ordinary economy Sunken/Spore and existing Terran/Protoss defenses; optional occupied-human MP2 and SpecialForces Kerri World bounded simulations. Original-engine timing/placement equivalence, complete human map playthrough and Android-device testing are not claimed.','buildSkipped':a.skip_build,'buildCommands':commands,'sourcesBefore':before,'sourcesAfter':after,'inputSha256':input_hashes,'binarySha256':digest(binary),'runs':runs}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
