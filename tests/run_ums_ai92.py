#!/usr/bin/env python3
"""Exercise give_money bytecode and optionally its real community-map regression."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--map',type=Path)
p.add_argument('--frames',type=int,default=12000)
p.add_argument('--skip-build',action='store_true')
p.add_argument('--report',type=Path,default=root/'validation/ums-ai92.json')
a=p.parse_args();stage=a.engine_dir.resolve();out=root/'build-native/ums-ai92';out.mkdir(parents=True,exist_ok=True)
def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def hashes():
 files=[Path(__file__).resolve(),root/'tests/native_ums_ai92.cpp',root/'tests/native_ums_integration89.cpp',root/'patches/native-ums-ai92.patch',*sorted((root/'native').rglob('*.cpp')),*sorted((root/'native').rglob('*.h')),*sorted(stage.glob('*.h')),*sorted((stage/'web').glob('*.h')),*sorted((stage/'ui').glob('*.h'))]
 return {os.path.relpath(f,root):digest(f) for f in files}
files={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
names=['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']
for name in names:
 if name.casefold() not in files:p.error('Missing caller archive: '+name)
input_hashes={name:digest(files[name.casefold()]) for name in names}
if a.map:input_hashes[a.map.name]=digest(a.map)
before=hashes();binary=out/'native-ums-ai92';smacker=out/'smacker.o'
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
 [os.environ.get('CXX','g++'),'-std=c++17','-O0','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_ai92.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
if not a.skip_build:
 for command in commands:subprocess.run(command,cwd=root,check=True)
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in names:
  target=Path(tmp)/name
  try:target.symlink_to(files[name.casefold()])
  except OSError:shutil.copy2(files[name.casefold()],target)
 command=[str(binary),tmp]
 if a.map:command += [str(a.map.resolve()),str(a.frames)]
 r=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=300)
 print(r.stdout+r.stderr,end='',flush=True)
after=hashes();after_inputs={name:digest(files[name.casefold()]) for name in names}
if a.map:after_inputs[a.map.name]=digest(a.map)
passed=before==after and input_hashes==after_inputs and r.returncode==0
report={'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':input_hashes==after_inputs,'scope':'Real native give_money bytecode with independent resource boundaries, high-bit balances, owner isolation, next opcode and exact save continuation. Optional real community map bounded simulation/render/save continuation; not full playthrough, original-engine differential or Android device testing.','buildSkipped':a.skip_build,'buildCommands':commands,'sourcesBefore':before,'sourcesAfter':after,'inputSha256':input_hashes,'binarySha256':digest(binary),'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr,'requestedMapFrames':a.frames if a.map else None,'mapSource':'https://scmscx.com/map/HyhjDjrt' if a.map and a.map.name.startswith('HyhjDjrt-') else None}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
