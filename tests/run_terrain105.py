#!/usr/bin/env python3
"""Recheck live terrain effects and independent cached path graph in ENGINE105."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
  *[ROOT/'tests'/n for n in ['run_terrain105.py','native_terrain105.cpp','native_eud_terrain99.cpp','native_ums_integration89.cpp','create_eud_terrain99.py','create_eud_vm95.py','create_ums_fixtures89.py','inspect_terrain_reference99.py']],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Bind every local native/vendor compilation input, including embedded
 # libgsm/stb C sources and .hpp dependencies, not just the engine .h files.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.cpp','.h','.hpp','.c','.cc','.ipp','.inc','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(paths))}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--retail-exe',type=Path);p.add_argument('--compile-lock',type=Path)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/terrain105');p.add_argument('--report',type=Path,default=ROOT/'validation/terrain105.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 if a.retail_exe:inputs[str(a.retail_exe.resolve())]=sha(a.retail_exe)
 steps=[];exe=out/'native-terrain105';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures'
 def run(name,command,timeout=1200,compile=False):
  command=list(map(str,command))
  if compile and a.compile_lock:command=['flock',str(a.compile_lock),*command]
  start=time.monotonic()
  try:r=subprocess.run(command,cwd=ROOT,text=True,encoding='utf-8',errors='replace',stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=timeout);code,text=r.returncode,r.stdout
  except subprocess.TimeoutExpired as ex:code=-1;text=(ex.stdout.decode('utf-8','replace')if isinstance(ex.stdout,bytes)else ex.stdout or '')+'\nTIMEOUT\n'
  log=out/(name+'.log');log.write_text(text);row=dict(name=name,command=command,exitCode=code,passed=code==0,seconds=round(time.monotonic()-start,3),log=log.name,logSha256=sha(log))
  for line in text.splitlines():
   if line.startswith('RESULT '):row['summary']=json.loads(line[7:])
  steps.append(row);print(name,'PASS'if row['passed']else'FAIL',flush=True)
  if not row['passed']:print(text[-6000:],flush=True)
  return row['passed']
 okay=run('fixtures',['python3',ROOT/'tests/create_eud_terrain99.py','--output-dir',fixtures]);fixture_rows=[dict(file=p.name,sha256=sha(p),original=True,license='CC0-1.0')for p in sorted(fixtures.glob('*.scx'))];fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in fixture_rows}
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Binary differs from source receipt'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ['','ui','web']],ROOT/'tests/native_terrain105.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],600)
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_terrain_reference99.py','--reference',a.retail_exe,'--output',out/'retail105.json'])and okay
 stable=before==snapshot();unchanged=all(sha(p)==v for p,v in inputs.items());fixture_stable=all(sha(p)==v for p,v in fixture_hashes.items())
 report=dict(testedBuild=105,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=fixture_rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_eud_terrain99.py'),binarySha256=sha(exe)if exe.exists()else None,buildSkipped=a.skip_build,steps=steps,limits=['Existing live terrain stores and native placement/movement are rechecked; raw writes deliberately preserve independent path regions.','No new path-builder or arbitrary path-region write API is implemented; no accepted map blocker requires one.','Static retail witnesses are not a retail differential gameplay run.','No physical Android or radio test is implied.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
