#!/usr/bin/env python3
"""Verify retained death-record movement state and canonical memory-card projection."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
  *[ROOT/'tests'/p for p in ('run_eud_deadmovement105.py','native_eud_deadmovement105.cpp','native_ums_integration89.cpp','create_eud_deadmovement105.py','create_eud_vm95.py','create_ums_fixtures89.py','inspect_eud_deadmovement105.py','eud_deadmovement105_reference.json')],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Include embedded vendor C sources and all local C/C++ headers.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--original-map',type=Path);p.add_argument('--retail-exe',type=Path);p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-deadmovement105');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-deadmovement105.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=sources();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
 if a.original_map:inputs[str(a.original_map.resolve())]=sha(a.original_map)
 if a.retail_exe:inputs[str(a.retail_exe.resolve())]=sha(a.retail_exe)
 exe=out/'native-eud-deadmovement105';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures';steps=[]
 def run(name,command,timeout=1200,accepted=(0,),compile=False):
  command=list(map(str,command))
  if compile and a.compile_lock:command=['flock',str(a.compile_lock),*command]
  start=time.monotonic()
  try:r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout);code,content=r.returncode,r.stdout
  except subprocess.TimeoutExpired as ex:code=-1;content=(ex.stdout.decode('utf-8','replace')if isinstance(ex.stdout,bytes)else ex.stdout or '')+'\nTIMEOUT\n'
  log=out/(name+'.log');log.write_text(content);row=dict(name=name,command=command,exitCode=code,passed=code in accepted,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in content.splitlines():
   for prefix in ('RESULT ','BOUNDARY ','PROBE '):
    if line.startswith(prefix):row['summary']=json.loads(line[len(prefix):])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(content[-5000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_deadmovement105.py','--output-dir',fixtures]);rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in rows}
 if a.skip_build:
  previous=json.loads(receipt.read_text());assert previous['sourceSha256']==before and previous['binarySha256']==sha(exe),'Current sources differ from compiled binary'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_eud_deadmovement105.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 compiled=okay
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],600)
 if a.original_map and compiled:
  for timing in (1,2):
   okay=run('original-'+str(timing),[exe,a.data.resolve(),a.original_map.resolve(),'probe',str(timing)],180,accepted=(0,3))and okay
   steps[-1]['compatibilityPass']=steps[-1]['exitCode']==0;steps[-1]['fullPlaythrough']=False
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_eud_deadmovement105.py','--exe',a.retail_exe])and okay
 stable=before==sources();unchanged=all(sha(path)==value for path,value in inputs.items());fixture_stable=all(sha(path)==value for path,value in fixture_hashes.items())
 report=dict(featureBuild=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_deadmovement105.py'),binarySha256=sha(exe)if exe.exists()else None,buildSkipped=a.skip_build,steps=steps,limits=['Movement-byte writes target only real allocated dead-list records and known state0..35. Live movement internals and arbitrary card/cloak edits remain unsupported.','Original maps are unchanged; bounded probes and explicit later boundaries are not full playthroughs.','No physical Android or radio test.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
