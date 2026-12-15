#!/usr/bin/env python3
"""Real command-card casts, fixed layout, ordinary controls, saves and exact replay."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 files=[p for d in ('native-engine','native','vendor')for p in (ROOT/d).rglob('*')if p.is_file()and p.suffix in suffix]
 files += [Path(__file__),ROOT/'tests/native_ums_buttons111.cpp',ROOT/'tests/native_ums_integration89.cpp',ROOT/'tests/create_ums_buttons111.py']
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(files)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/buttons111');p.add_argument('--report',type=Path,default=ROOT/'validation/ums-buttons111.json');p.add_argument('--skip-build',action='store_true');p.add_argument('--build-only',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
 subprocess.run(['python3',ROOT/'tests/create_ums_buttons111.py','--output-dir',out/'fixtures'],check=True)
 before=sources();inputs={str(x.resolve()):sha(x)for x in [*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],*(out/'fixtures').glob('*.scx')]};exe=out/'native-buttons111';receipt=out/'binary-sources.json';steps=[]
 def run(name,cmd,timeout=1800):
  work=out/name;work.mkdir(exist_ok=True);log=work/'run.log';start=time.monotonic()
  with log.open('w')as f:
   try:code=subprocess.run(list(map(str,cmd)),cwd=work,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
   except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
  rows=[json.loads(x[7:])for x in log.read_text(errors='replace').splitlines()if x.startswith('RESULT ')]
  result=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),summary=rows[-1]if rows else{},log=str(log),logSha256=sha(log));print(name,code,flush=True)
  if code:print(log.read_text(errors='replace')[-3000:],flush=True)
  return result
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sources']==before and old['binary']==sha(exe),'Stale buttons binary';built=True
 else:
  steps.append(run('compile-smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']))
  if steps[-1]['exitCode']==0:steps.append(run('compile-native',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],ROOT/'tests/native_ums_buttons111.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe],3600))
  built=all(x['exitCode']==0 for x in steps)and before==sources()
  if built:receipt.write_text(json.dumps(dict(sources=before,binary=sha(exe)),indent=2)+'\n')
 runs=[]
 if built and not a.build_only:
  def context(t):
   authored,enabled=t;kind='authored'if authored else'ordinary';return run(f'{kind}-input{enabled}',[exe,a.data.resolve(),out/'fixtures'/('ums111-stockcards-'+kind+'.scx'),authored,enabled])
  with ThreadPoolExecutor(max_workers=2)as pool:runs=list(pool.map(context,[(x,y)for x in (0,1)for y in (0,1)]))
 stable=before==sources();unchanged=all(sha(k)==v for k,v in inputs.items());passed=built and not a.build_only and stable and unchanged and len(runs)==4 and all(r['exitCode']==0 and r['summary'].get('passed')is True for r in runs)
 report=dict(build=111,passed=passed,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=inputs,binary=str(exe),binarySha256=sha(exe)if exe.exists()else None,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,steps=steps,runs=runs,limits=['Original CC0 regression fixtures; not community-map playthroughs.','Mind Control ownership changes are tested separately from Poker SOLO, which closes the other player ban targets.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed or(a.build_only and built)else 1
if __name__=='__main__':raise SystemExit(main())
