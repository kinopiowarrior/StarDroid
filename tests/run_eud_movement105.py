#!/usr/bin/env python3
"""Verify raw Flingy bytes, native movement consumers, saves/replays and unchanged Bounce boundary."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
  *[ROOT/'tests'/p for p in ('run_eud_movement105.py','native_eud_movement105.cpp','native_eud_memory105_retained.cpp','native_ums_integration89.cpp','create_eud_movement105.py','create_eud_vm95.py','create_ums_fixtures89.py','eud_movement105_reference.json','inspect_eud_movement105.py')],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Include embedded vendor C sources and all local C/C++ headers.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--retail-exe',type=Path);p.add_argument('--original-map',type=Path);p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-movement105');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-movement105.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=sources();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
 for path in (a.retail_exe,a.original_map):
  if path:inputs[str(path.resolve())]=sha(path)
 steps=[];exe=out/'native-eud-movement105';memory=out/'native-eud-memory105';fixtures=out/'fixtures';receipt=exe.with_suffix('.sources.json')
 def run(name,command,timeout=1200,accepted=(0,),compile=False,sanitize=False):
  command=list(map(str,command))
  if compile and a.compile_lock:command=['flock',str(a.compile_lock),*command]
  env=dict(os.environ)
  if sanitize:env.update(ASAN_OPTIONS='detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
  start=time.monotonic()
  try:r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout,env=env);code,content=r.returncode,r.stdout
  except subprocess.TimeoutExpired as ex:code=-1;content=(ex.stdout.decode('utf-8','replace')if isinstance(ex.stdout,bytes)else ex.stdout or '')+'\nTIMEOUT\n'
  log=out/(name+'.log');log.write_text(content);row=dict(name=name,command=command,exitCode=code,passed=code in accepted,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in content.splitlines():
   for prefix in ('RESULT ','BOUNDARY ','PROBE '):
    if line.startswith(prefix):row['summary']=json.loads(line[len(prefix):])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(content[-5000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_movement105.py','--output-dir',fixtures]);rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in rows}
 if a.skip_build:
  previous=json.loads(receipt.read_text());assert previous['sourceSha256']==before and previous['binarySha256']==sha(exe) and previous['memoryBinarySha256']==sha(memory),'Current sources differ from compiled binaries'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_eud_movement105.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:okay=run('build-memory',['g++','-std=c++17','-O1','-g1','-fsanitize=address,undefined','-fno-sanitize=null','-fno-omit-frame-pointer','-I'+str(ROOT/'native-engine'),ROOT/'tests/native_eud_memory105_retained.cpp','-o',memory],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),memoryBinarySha256=sha(memory)),indent=2)+'\n')
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],600)
 if memory.exists():okay=run('retained-memory',[memory],sanitize=True)and okay
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_eud_movement105.py','--exe',a.retail_exe])and okay
 if a.original_map and exe.exists():
  for timing in (1,2):
   boundary=run('bounce-'+str(timing),[exe,a.data.resolve(),a.original_map.resolve(),'probe',str(timing)],180,accepted=(0,3));okay=boundary and okay;steps[-1]['compatibilityPass']=steps[-1]['exitCode']==0;steps[-1]['fullPlaythrough']=False
 stable=before==sources();unchanged=all(sha(path)==value for path,value in inputs.items());fixture_stable=all(sha(path)==value for path,value in fixture_hashes.items())
 report=dict(featureBuild=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_movement105.py'),binarySha256=sha(exe)if exe.exists()else None,memoryBinarySha256=sha(memory)if memory.exists()else None,buildSkipped=a.skip_build,steps=steps,sanitizerExclusions=['Null-member intrusive-list sentinel offset checks.','LeakSanitizer cannot inspect sibling host tasks.'],limits=['Retail references verify byte meaning and branch conditions; the suite does not execute the Windows executable.','Original Bounce is tested unchanged and all later boundaries are retained; bounded probes are not full playthroughs.','No physical Android or two-phone radio test.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
