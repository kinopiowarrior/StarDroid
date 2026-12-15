#!/usr/bin/env python3
"""Exercise AI ownership, elapsed-time branches, research waits and persistent thread control."""
from pathlib import Path
import argparse, datetime, hashlib, json, os, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--compile-lock',type=Path)
p.add_argument('--report',type=Path,default=root/'validation/ums-ai111.json')
a=p.parse_args();stage=a.engine_dir.resolve();out=root/'build-native/ums-ai111';out.mkdir(parents=True,exist_ok=True)
def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def hashes():
 files=[Path(__file__).resolve(),root/'tests/native_ums_ai111.cpp',root/'tests/native_ums_integration89.cpp',root/'patches/native-ums-ai111.patch',root/'app/src/main/assets/native/weave.scx',*sorted((root/'native').rglob('*.cpp')),*sorted((root/'native').rglob('*.h')),*sorted(stage.glob('*.h')),*sorted((stage/'web').glob('*.h')),*sorted((stage/'ui').glob('*.h'))]
 return {os.path.relpath(f,root):digest(f) for f in files}
files={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
names=['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']
for name in names:
 if name.casefold() not in files:p.error('Missing caller archive: '+name)
input_hashes={str(files[name.casefold()]):digest(files[name.casefold()]) for name in names}
before=hashes();binary=out/'native-ums-ai111';smacker=out/'smacker.o'
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
 [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_ai111.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
if not a.skip_build:
 for command in commands:subprocess.run((['flock',str(a.compile_lock)] if a.compile_lock else [])+command,cwd=root,check=True)
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in names:
  target=Path(tmp)/name
  try:target.symlink_to(files[name.casefold()])
  except OSError:shutil.copy2(files[name.casefold()],target)
 command=[str(binary),tmp]
 r=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=300)
 print(r.stdout+r.stderr,end='',flush=True)
after=hashes();after_inputs={str(files[name.casefold()]):digest(files[name.casefold()]) for name in names}
passed=before==after and input_hashes==after_inputs and r.returncode==0
report={'build':111,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':input_hashes==after_inputs,'scope':'Real native ordinary AI bytecode: owned objects versus queued production, elapsed-minute branches, player-wide research-start waits, cross-player deferred thread kill, thread reclamation, saved continuation, sync hashing, schema19-to20 thread migration, and bounded StarEdit generic-target/patrol adaptation with actual round-trip movement. Not full AI parity or a physical Android test.','buildSkipped':a.skip_build,'buildCommands':commands,'command':command,'binary':str(binary),'sourceSha256':before,'sourcesBefore':before,'sourcesAfter':after,'inputSha256':input_hashes,'binarySha256':digest(binary),'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
