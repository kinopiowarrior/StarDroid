#!/usr/bin/env python3
"""Run retained authored UMS victory/defeat, settings, cooperative lockstep and unit reuse regressions."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, shutil, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True)
p.add_argument('--engine-dir',type=Path,default=root/'native-engine')
p.add_argument('--skip-build',action='store_true')
p.add_argument('--compile-lock',type=Path)
p.add_argument('--report',type=Path,default=root/'validation/ums-regression117.json')
a=p.parse_args();a.compile_lock=a.compile_lock or root.parent/'private/native-compile-a117.lock';stage=a.engine_dir.resolve();out=root/'build-native/ums-regression117';out.mkdir(parents=True,exist_ok=True)
def digest(path):
 h=hashlib.sha256()
 with path.open('rb') as f:
  for chunk in iter(lambda:f.read(1024*1024),b''):h.update(chunk)
 return h.hexdigest()
def hashes():
 files=[Path(__file__).resolve(),root/'tests/native_ums_regression117.cpp',root/'tests/native_ums_integration89.cpp',root/'app/src/main/assets/native/weave.scx',*sorted((root/'native').rglob('*.cpp')),*sorted((root/'native').rglob('*.h')),*sorted(stage.glob('*.h')),*sorted((stage/'web').glob('*.h')),*sorted((stage/'ui').glob('*.h'))]
 files.extend(p for folder in ('native','native-engine','vendor') for p in (root/folder).rglob('*') if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 files.extend(root/'tests'/n for n in ('create_ums_fixtures89.py','score_difficulty_checks117.h'))
 return {os.path.relpath(f,root):digest(f) for f in sorted(set(files))}
files={f.name.casefold():f.resolve() for f in a.data.iterdir() if f.is_file()}
names=['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']
for name in names:
 if name.casefold() not in files:p.error('Missing caller archive: '+name)
input_hashes={str(files[name.casefold()]):digest(files[name.casefold()]) for name in names}
fixtures=out/'fixtures';subprocess.run(['python3',str(root/'tests/create_ums_fixtures89.py'),'--output-dir',str(fixtures)],cwd=root,check=True,stdout=subprocess.DEVNULL)
for path in fixtures.glob('*.scx'):input_hashes[str(path.resolve())]=digest(path)
before=hashes();binary=out/'native-ums-regression117';smacker=out/'smacker.o'
commands=[['gcc','-O2','-c',str(root/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],
 [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(d) for d in [stage,stage/'ui',stage/'web']],str(root/'tests/native_ums_regression117.cpp'),str(root/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
receipt=out/'binary.sources.json'
if not a.skip_build:
 a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
 with a.compile_lock.open('a') as lock:
  print('Waiting for shared native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
  driver=Path(__file__).resolve().relative_to(root).as_posix();latest=hashes()
  if before[driver]!=latest[driver]:raise RuntimeError('Loaded regression driver changed while queued')
  before=latest
  if any(digest(Path(n))!=h for n,h in input_hashes.items()):raise RuntimeError('Regression fixture/input changed while queued')
  for command in commands:subprocess.run(command,cwd=root,check=True)
 if before!=hashes():raise RuntimeError('Sources changed during compilation; rebuild required')
 receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=digest(binary)),indent=2)+'\n')
else:
 prior=json.loads(receipt.read_text())
 if prior.get('sourceSha256')!=before or prior.get('binarySha256')!=digest(binary):raise RuntimeError('Binary does not match current sources')
score_output=out/'score-difficulty117-fixtures';score_output.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix='data-',dir=out) as tmp:
 for name in names:
  target=Path(tmp)/name
  try:target.symlink_to(files[name.casefold()])
  except OSError:shutil.copy2(files[name.casefold()],target)
 command=[str(binary),tmp,str(fixtures),str(score_output)]
 r=subprocess.run(command,cwd=root,capture_output=True,text=True,timeout=900)
 print(r.stdout+r.stderr,end='',flush=True)
after=hashes();after_inputs={path:digest(Path(path)) for path in input_hashes}
passed=before==after and input_hashes==after_inputs and r.returncode==0
report={'build':117,'retainedTestBuild':113,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'passed':passed,'sourceUnchangedDuringRun':before==after,'callerInputsUnchangedDuringRun':input_hashes==after_inputs,'scope':'Current117 replay/save/lockstep regression using unchanged authored ordinary UMS scenarios: fixed map settings and rescue players, custom stats, five defense waves with actual victory and player-command defeat, cooperative viewpoints and stable unit reuse. No full community/campaign playthrough claim.','buildSkipped':a.skip_build,'buildCommands':commands,'command':command,'binary':str(binary),'sourceSha256':before,'sourcesBefore':before,'sourcesAfter':after,'inputSha256':input_hashes,'binarySha256':digest(binary),'exitCode':r.returncode,'stdout':r.stdout,'stderr':r.stderr}
report['scoreFixtureSha256']={str(path.resolve()):digest(path) for path in sorted(score_output.glob('*.stats'))}
for line in r.stdout.splitlines():
 if line.startswith('SCORE_RESULT '):report['scoreChecks']=json.loads(line[len('SCORE_RESULT '):])
 if line.startswith('RESULT '):report['umsChecks']=json.loads(line[len('RESULT '):])
if not report.get('scoreChecks',{}).get('passed') or not report.get('umsChecks',{}).get('passed'):
 passed=False;report['passed']=False
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
