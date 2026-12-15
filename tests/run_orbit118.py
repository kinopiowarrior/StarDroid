#!/usr/bin/env python3
"""Reproducible native QA for the original Dead Man's Orbit EUD map.
Full-play cases issue ordinary human commands; diagnostic fixtures are labelled.
"""
from pathlib import Path
import argparse, concurrent.futures, datetime, fcntl, hashlib, json, os, shutil, subprocess, tempfile, time, zipfile
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--data',type=Path,required=True);p.add_argument('--skip-build',action='store_true');p.add_argument('--compile-lock',type=Path)
p.add_argument('--cases',nargs='*');p.add_argument('--report',type=Path,default=ROOT/'validation/orbit118.json');p.add_argument('--jobs',type=int,default=2)
a=p.parse_args();out=ROOT/'build-native/orbit118/final';out.mkdir(parents=True,exist_ok=True)
def sha(path):
 h=hashlib.sha256()
 with Path(path).open('rb') as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def rel(path):return os.path.relpath(path,ROOT)
def compiled_sources():
 files=[ROOT/'tests'/n for n in ('native_orbit118.cpp','orbit_cases118.h','orbit_economics118.h','orbit_scale118.h','orbit_poker_oracle118.h','native_ums_integration89.cpp')]
 files += [f for directory in ('native','native-engine','vendor') for f in (ROOT/directory).rglob('*') if f.is_file() and f.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl')]
 return {rel(f):sha(f) for f in sorted(set(files))}
mapfile=ROOT/'dist/DeadMansOrbit-PokerDefense-v1.scx';archive=ROOT/'dist/DeadMansOrbit-map-source-v1.zip';manifest_path=ROOT/'docs/DEAD_MANS_ORBIT_SOURCE118.json'
manifest=json.loads(manifest_path.read_text());generator_sources={name:sha(ROOT/name) for name in manifest['files']}
sources={**compiled_sources(),**generator_sources,rel(Path(__file__)):sha(__file__), 'tests/orbit_poker_oracle118.cpp':sha(ROOT/'tests/orbit_poker_oracle118.cpp')}
inputs={str(f.resolve()):sha(f) for f in [mapfile,archive,manifest_path,ROOT/'docs/DEAD_MANS_ORBIT_RUNTIME118.json',*[a.data/name for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
binary=out/'native-orbit118';receipt=out/'binary.sources.json';smacker=out/'smacker.o'
commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(smacker)],['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/x) for x in ('native-engine','native-engine/ui','native-engine/web')],str(ROOT/'tests/native_orbit118.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(smacker),'-o',str(binary)]]
if not a.skip_build:
 lockpath=a.compile_lock or ROOT.parent/'private/native-compile-b118.lock';lockpath.parent.mkdir(parents=True,exist_ok=True)
 with lockpath.open('a') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX);before=compiled_sources()
  with (out/'compile.log').open('w') as log:
   for cmd in commands:subprocess.run(cmd,cwd=ROOT,check=True,stdout=log,stderr=subprocess.STDOUT)
 if before!=compiled_sources():raise RuntimeError('Native inputs changed during build')
 receipt.write_text(json.dumps({'sourceSha256':before,'binarySha256':sha(binary),'commands':commands},indent=2)+'\n')
else:
 prior=json.loads(receipt.read_text())
 if prior['sourceSha256']!=compiled_sources() or prior['binarySha256']!=sha(binary):raise RuntimeError('Stale native executable')
snapshot=out/'map.scx';shutil.copy2(mapfile,snapshot);inputs[str(snapshot.resolve())]=sha(snapshot)
CASES={
 'scale':('scale',15,3,4000),'admission':('admission',1,0,2000),'isolation':('isolation',15,0,2000),'rewards':('rewards',1,0,2000),'controls':('controls',1,0,2000), 'evaluate':('evaluate',1,0,4000),'economics':('economics',1,0,3000),'effects':('effects',1,0,3000),
 'leave_sparse':('leave',9,3,3000),'save_solo':('continuation',1,0,4000),'save_network_sparse':('continuation',9,3,4000),
 'lockstep_four':('parity',15,0,2000),'lockstep_sparse':('parity',9,3,2000),
 'win_one':('win',1,0,65000),'win_two':('win',3,0,65000),'win_three':('win',7,0,65000),'win_four':('win',15,0,65000),'win_sparse_solo':('win',8,3,65000),
 'lose_unattended':('fold',1,0,65000),'lose_evacuated':('evacuate',1,0,65000),
 'classic_timing':('inspect',1,0,2600),'presentation':('inspect',1,0,1600),
}
selected=a.cases or list(CASES)
unknown=set(selected)-set(CASES)
if unknown:p.error('Unknown cases: '+str(unknown))
def run_case(name):
 mode,mask,local,frames=CASES[name];directory=out/name
 if directory.exists():shutil.rmtree(directory)
 directory.mkdir()
 cmd=[str(binary),str(a.data.resolve()),str(snapshot),mode,str(mask),str(local),str(frames),str(directory)]
 env=dict(os.environ);env['ORBIT118_MAX_REDRAWS']='2';env['ORBIT118_TIMING']='1' if name=='classic_timing' else '2'
 start=time.monotonic();r=subprocess.run(cmd,cwd=ROOT,env=env,capture_output=True,text=True,timeout=1000);duration=time.monotonic()-start
 log=directory/'run.log';log.write_text(r.stdout+r.stderr)
 result=None
 for line in (r.stdout+r.stderr).splitlines():
  if line.startswith('RESULT '):result=json.loads(line[7:])
 passed=r.returncode==0 and bool(result and result.get('passed'))
 if name=='classic_timing':passed=passed and result.get('peakWave',0)>=2
 print(name, 'PASS' if passed else 'FAIL',f'{duration:.1f}s',result,flush=True)
 return {'name':name,'command':cmd,'environment':{k:env[k] for k in ('ORBIT118_MAX_REDRAWS','ORBIT118_TIMING')},'elapsedSeconds':duration,'exitCode':r.returncode,'passed':passed,'result':result,'log':str(log),'logSha256':sha(log)}
with concurrent.futures.ThreadPoolExecutor(max_workers=a.jobs) as pool:results=list(pool.map(run_case,selected))
# Independent exhaustive poker oracle has a separate executable and no map source import.
oracle=out/'poker-oracle';oracle_cmd=['g++','-std=c++17','-O2',str(ROOT/'tests/orbit_poker_oracle118.cpp'),'-o',str(oracle)];subprocess.run(oracle_cmd,check=True,cwd=ROOT)
q=subprocess.run([str(oracle)],capture_output=True,text=True,check=True);(out/'oracle.log').write_text(q.stdout+q.stderr)
oracle_proof={'command':[str(oracle)],'buildCommand':oracle_cmd,'binarySha256':sha(oracle),'exitCode':q.returncode,'stdout':q.stdout}
# Standalone source reproduction, with only the six distributed source files.
with tempfile.TemporaryDirectory(prefix='orbit-source-') as temporary:
 clean=Path(temporary)
 with zipfile.ZipFile(archive) as z:z.extractall(clean)
 cwd=clean/manifest.get('reproductionWorkingDirectory',manifest.get('archivePrefix','').rstrip('/'))
 generated=clean/'rebuilt.scx';cmd=[s.replace('{output}',str(generated)) for s in manifest.get('reproductionCommand',['python3','scripts/create_orbit118.py','--output','{output}'])]
 reproduced=subprocess.run(cmd,cwd=cwd,capture_output=True,text=True,check=True)
 reproduction={'passed':sha(generated)==sha(mapfile),'mapSha256':sha(mapfile),'outputSha256':sha(generated),'sourceArchiveSha256':sha(archive),'sourceManifestSha256':sha(manifest_path),'command':cmd,'workingDirectory':str(cwd),'stdout':reproduced.stdout}
captures=[]
for case,name in [('controls','table-initial'),('controls','table-held'),('controls','table-repair'),('presentation','table-start'),('presentation','table-start-zoom2'),('presentation','vault-battle'),('presentation','vault-battle-zoom-half')]:
 if case not in selected or not next((r['passed'] for r in results if r['name']==case),False):continue
 frame=out/case/(name+'.ppm');wire=Path(str(frame)+'.eud.txt');metadata=Path(str(frame)+'.json')
 if frame.exists() and wire.exists() and metadata.exists():
  meta=json.loads(metadata.read_text());meta['mapSha256']=sha(snapshot);metadata.write_text(json.dumps(meta,indent=2)+'\n');captures.append({'name':case+'-'+name,'frame':str(frame),'wire':str(wire),'metadata':str(metadata)})
capture_manifest=out/'captures.json';capture_manifest.write_text(json.dumps(captures,indent=2)+'\n')
hud_hashes={str(capture_manifest):sha(capture_manifest)}
for c in captures:
 for key in ('frame','wire','metadata'):hud_hashes[c[key]]=sha(c[key])
unchanged=sources=={**compiled_sources(),**{name:sha(ROOT/name) for name in manifest['files']},rel(Path(__file__)):sha(__file__),'tests/orbit_poker_oracle118.cpp':sha(ROOT/'tests/orbit_poker_oracle118.cpp')}
input_same=all(sha(Path(f))==h for f,h in inputs.items())
complete=set(selected)==set(CASES)
passed=complete and unchanged and input_same and all(r['passed'] for r in results) and reproduction['passed']
report={'build':118,'engineVersion':117,'passed':passed,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'scope':'Independent native QA of original Dead Man\'s Orbit: genuine ordinary-command full playthroughs plus explicitly bounded diagnostic rules fixtures. Automated strategy, not a claim of human multiplayer playtesting.','completeCaseInventory':complete,'requiredCases':list(CASES),'cases':results,'sourceSha256':sources,'inputSha256':inputs,'sourceUnchangedDuringRun':unchanged,'callerInputsUnchangedDuringRun':input_same,'binary':str(binary),'binarySha256':sha(binary),'executableSha256':{str(binary):sha(binary),str(oracle):sha(oracle)},'buildCommands':commands,'oracle':oracle_proof,'sourceReproduction':reproduction,'hudCaptureSha256':hud_hashes,'capturesManifest':str(capture_manifest)}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if not passed:raise SystemExit(1)
