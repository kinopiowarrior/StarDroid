#!/usr/bin/env python3
"""Exercise all four CPU policies through production setup, save, lockstep and replay."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--compile-lock',type=Path)
p.add_argument('--report',type=Path,default=root/'validation/ai-difficulty115.json')
a=p.parse_args();a.compile_lock=a.compile_lock or root.parent/'private/native-compile.lock';stage=a.engine_dir.resolve();out=root/'build-native/ai-difficulty115';out.mkdir(parents=True,exist_ok=True)
def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
 return h.hexdigest()
driver=Path(__file__).resolve();loaded_driver_hash=digest(driver)
def hashes():
 files=[Path(__file__).resolve(),root/'tests/native_ai_difficulty112.cpp',root/'tests/native_ums_integration89.cpp',root/'tests/create_ums_fixtures89.py',root/'patches/native-ai-difficulty112.patch',root/'app/src/main/assets/native/weave.scx']
 suffixes={'.c','.cc','.cpp','.cxx','.h','.hpp','.hxx','.inc','.inl','.def'}
 for directory in [root/'native',stage,root/'vendor']:
  files.extend(f for f in directory.rglob('*') if f.is_file() and f.suffix.casefold() in suffixes)
 return {os.path.relpath(f,root):digest(f) for f in sorted(set(files))}
files={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
names=['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']
for name in names:
 if name.casefold() not in files:p.error('Missing caller archive: '+name)
input_hashes={str(files[name.casefold()]):digest(files[name.casefold()]) for name in names}
fixtures=out/'fixtures';subprocess.run(['python3',str(root/'tests/create_ums_fixtures89.py'),'--output-dir',str(fixtures)],cwd=root,check=True,stdout=subprocess.DEVNULL)
input_hashes[str(fixtures/'ums89-settings.scx')]=digest(fixtures/'ums89-settings.scx')
binary=out/'native-ai-difficulty112';smacker=out/'smacker.o'
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
 [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ai_difficulty112.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
receipt=out/'compiled-inputs112.json'
if a.skip_build:
 before=hashes()
 if not receipt.is_file():raise SystemExit('No source-bound compile receipt; rebuild this harness.')
 compiled=json.loads(receipt.read_text())
 if compiled.get('sourceSha256')!=before or compiled.get('commands')!=commands or not binary.is_file() or compiled.get('binarySha256')!=digest(binary):raise SystemExit('Compiled harness does not match current sources; rebuild it.')
else:
 a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
 with a.compile_lock.open('a') as lock:
  print('Waiting for canonical native compile lock',flush=True)
  fcntl.flock(lock,fcntl.LOCK_EX)
  if digest(driver)!=loaded_driver_hash:raise SystemExit('Runner changed while queued; restart the validation.')
  # Bind the sources actually compiled, after any earlier queued gate finishes.
  before=hashes()
  for command in commands:subprocess.run(command,cwd=root,check=True)
  if before==hashes():receipt.write_text(json.dumps({'sourceSha256':before,'binarySha256':digest(binary),'commands':commands},indent=2)+'\n')
  elif receipt.exists():receipt.unlink()

with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in names:
  target=Path(tmp)/name
  try:target.symlink_to(files[name.casefold()])
  except OSError:shutil.copy2(files[name.casefold()],target)
 command=[str(binary),tmp,str(fixtures/'ums89-settings.scx')]
 r=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=900)
 print(r.stdout+r.stderr,end='',flush=True)
after=hashes();after_inputs={path:digest(Path(path)) for path in input_hashes}
passed=before==after and input_hashes==after_inputs and r.returncode==0
report={'build':115,'retainedTestBuild':112,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':input_hashes==after_inputs,'scope':'Real native all24 race/difficulty/Classic-BroodWar launch combinations, imported original custom-level scripts versus retained Easy/Normal/Hard scripts, normal production, strict setup bounds, wrong-policy restore rejection, saved continuation, replay recording/linear playback/seek, hash separation and UMS CPU-independence/map-script dispatch. No claim of frame-perfect retail AI parity or physical Android networking.','buildSkipped':a.skip_build,'buildCommands':commands,'command':command,'binary':str(binary),'sourceSha256':before,'sourcesBefore':before,'sourcesAfter':after,'inputSha256':input_hashes,'binarySha256':digest(binary),'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
