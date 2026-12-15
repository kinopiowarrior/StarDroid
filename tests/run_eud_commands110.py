#!/usr/bin/env python3
"""Build and verify bounded owner command queues and real native effects."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
  *[ROOT/'tests'/p for p in ('run_eud_commands110.py','native_eud_commands110.cpp','retained108_commands.cpp','retained110_commands.cpp','native_eud_commands108.cpp','create_eud_commands108.py','native_ums_integration89.cpp','create_eud_commands110.py','create_eud_commands105.py','create_eud_vm95.py','create_ums_fixtures89.py','inspect_eud_commands108.py','eud_commands108_reference.json','inspect_eud_pause104.py','eud_pause104_reference.json')],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Include embedded vendor C sources and all local C/C++ headers.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.h','.hpp','.c','.cpp','.cc','.inc','.ipp','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in paths}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--expected-engine',type=int,default=110);p.add_argument('--data',type=Path,required=True);p.add_argument('--reference-exe',type=Path);p.add_argument('--compile-lock',type=Path);p.add_argument('--output',type=Path,default=ROOT/'build-native/eud-commands110');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-commands110.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=sources();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
 if a.reference_exe:inputs[str(a.reference_exe.resolve())]=sha(a.reference_exe)
 exe=out/'native-eud-commands110';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures';steps=[]
 def run(name,command,timeout=1200,accepted=(0,),compile=False):
  command=list(map(str,command))
  if compile and a.compile_lock:command=['flock',str(a.compile_lock),*command]
  start=time.monotonic();log=out/(name+'.log')
  with log.open('w') as output:
   try:r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=output,stderr=subprocess.STDOUT,timeout=timeout);code=r.returncode
   except subprocess.TimeoutExpired:code=-1;output.write('\nTIMEOUT\n')
  content=log.read_text(encoding='utf-8',errors='replace');row=dict(name=name,command=command,exitCode=code,passed=code in accepted,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in content.splitlines():
   for prefix in ('RESULT ','BOUNDARY ','PROBE '):
    if line.startswith(prefix):row['summary']=json.loads(line[len(prefix):])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(content[-5000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_commands110.py','--output-dir',fixtures]);rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in rows}
 if a.skip_build:
  previous=json.loads(receipt.read_text());assert previous['sourceSha256']==before and previous['binarySha256']==sha(exe),'Current sources differ from compiled binary'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ('','ui','web')],ROOT/'tests/native_eud_commands110.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 if a.reference_exe and okay:
  okay=run('reference',['python3',ROOT/'tests/inspect_eud_commands108.py','--exe',a.reference_exe.resolve()])
  okay=run('resume-reference',['python3',ROOT/'tests/inspect_eud_pause104.py','--exe',a.reference_exe.resolve()])and okay
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures,a.expected_engine],1200)
 stable=before==sources();unchanged=all(sha(path)==value for path,value in inputs.items());fixture_stable=all(sha(path)==value for path,value in fixture_hashes.items())
 report=dict(featureBuild=110,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_commands110.py'),binarySha256=sha(exe)if exe.exists()else None,buildSkipped=a.skip_build,steps=steps,limits=['Twenty-eight additional classic gameplay packets use ordinary native consumers; client/provider/replay/cheat/pause/leave commands and host extensions remain unsupported.','Original maps are unchanged; bounded probes and explicit later boundaries are not full playthroughs.','Authored queues are deferred while shared pause is active; queued Resume executes only after external input resumes the world.','No physical Android or radio test.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
