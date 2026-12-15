#!/usr/bin/env python3
"""Real classic flag orders, CTF callback, carry state, saves, replays and viewpoints."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def snapshot():
 paths=[*sorted((ROOT/'native-engine').rglob('*.h')),*sorted((ROOT/'native-engine/web').glob('*.cpp')),*sorted((ROOT/'native').rglob('*.h')),*sorted((ROOT/'native').rglob('*.cpp')),
  *[ROOT/'tests'/n for n in ['create_powerups111.py','run_powerups111.py','native_powerups111.cpp','native_ums_integration89.cpp','create_ctf105.py','create_eud_vm95.py','create_ums_fixtures89.py','inspect_ctf105.py','inspect_powerups111.py']],ROOT/'scripts/rebuild_mission_mpq.py',ROOT/'vendor/libsmacker/smacker.c',ROOT/'vendor/libsmacker/smacker.h']
 # Bind every local native/vendor compilation input, including embedded
 # libgsm/stb C sources and .hpp dependencies, not just the engine .h files.
 paths.extend(p for folder in ('native','native-engine','vendor') for p in (ROOT/folder).rglob('*')
              if p.is_file() and p.suffix in ('.cpp','.h','.hpp','.c','.cc','.ipp','.inc','.inl'))
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(paths))}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--retail-exe',type=Path);p.add_argument('--compile-lock',type=Path)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/powerups111');p.add_argument('--report',type=Path,default=ROOT/'validation/powerups111.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=snapshot();inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 if a.retail_exe:inputs[str(a.retail_exe.resolve())]=sha(a.retail_exe)
 steps=[];exe=out/'native-powerups111';receipt=exe.with_suffix('.sources.json');fixtures=out/'fixtures'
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
 okay=run('fixtures',['python3',ROOT/'tests/create_powerups111.py','--output-dir',fixtures]);fixture_rows=json.loads((fixtures/'fixtures.json').read_text());fixture_hashes={str((fixtures/r['file']).resolve()):r['sha256']for r in fixture_rows}
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe),'Binary differs from source receipt'
 else:
  okay=run('build-smacker',['gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],compile=True)and okay
  if okay:okay=run('build-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/s)for s in ['','ui','web']],ROOT/'tests/native_powerups111.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],compile=True)
  if okay:receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe)),indent=2)+'\n')
 if okay:okay=run('native',[exe,a.data.resolve(),fixtures],1200)
 if a.retail_exe:okay=run('retail',['python3',ROOT/'tests/inspect_powerups111.py','--exe',a.retail_exe,'--output',out/'retail111.json'])and okay
 stable=before==snapshot();unchanged=all(sha(p)==v for p,v in inputs.items());fixture_stable=all(sha(p)==v for p,v in fixture_hashes.items())
 report=dict(testedBuild=111,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=okay and stable and unchanged and fixture_stable,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,fixturesUnchangedDuringRun=fixture_stable,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixture_hashes,fixtures=fixture_rows,fixtureGeneratorSha256=sha(ROOT/'tests/create_powerups111.py'),binarySha256=sha(exe)if exe.exists()else None,buildSkipped=a.skip_build,steps=steps,limits=['CTF lifecycle is implemented for UMS/EUD authored flag units/orders; this does not add a separate Capture The Flag lobby mode.','UMS scoring and victory remain map-authored, as verified by the fixture score trigger.','Static retail witnesses are not a differential retail gameplay run.','No physical Android or radio test is implied.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if report['passed']else 1
if __name__=='__main__':raise SystemExit(main())
