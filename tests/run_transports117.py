#!/usr/bin/env python3
"""Source-bound transport regression with an exact reverse-patch negative control."""
from pathlib import Path
import argparse,datetime,fcntl,hashlib,json,os,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(path):
 h=hashlib.sha256()
 with Path(path).open('rb')as f:
  for b in iter(lambda:f.read(1<<20),b''):h.update(b)
 return h.hexdigest()
def sources():
 suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.inl','.def'}
 files=[p for d in ('native-engine','native','vendor')for p in (ROOT/d).rglob('*')if p.is_file()and p.suffix in suffix]
 files +=[ROOT/n for n in ('tests/run_transports117.py','tests/native_transports117.cpp','tests/native_ums_integration89.cpp','tests/create_gameplay113.py','tests/create_ums_fixtures89.py','patches/native-transports117.patch')]
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(files))}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-header',type=Path,help='Optional externally supplied baseline header; default creates exact patch-off control');p.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile.lock');p.add_argument('--output',type=Path,default=ROOT/'build-native/transports117');p.add_argument('--report',type=Path,default=ROOT/'validation/transports117.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
 subprocess.run(['python3',ROOT/'tests/create_gameplay113.py','--output-dir',out/'fixtures'],check=True)
 def run(name,cmd,timeout=3600):
  log=out/(name+'.log');start=time.monotonic()
  with log.open('w')as f:
   try:code=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
   except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
  content=log.read_text(errors='replace');rows=[json.loads(x[7:])for x in content.splitlines()if x.startswith('RESULT ')]
  r=dict(name=name,exitCode=code,seconds=round(time.monotonic()-start,2),summary=rows[-1]if rows else{},log=str(log),logSha256=sha(log));print(name,code,flush=True)
  if code:print(content[-5000:],flush=True)
  return r
 receipt=out/'compiled-inputs117.json';commands=[];steps=[];targets=[('candidate',ROOT)]
 targets.append(('baseline',out/'baseline-transports116'))
 def command(name,root):return [os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(root/'native-engine'/d)for d in ('','ui','web')],root/'tests/native_transports117.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',out/('native-transports117-'+name)]
 commands=[['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']]+[command(n,r)for n,r in targets];commands=[list(map(str,c))for c in commands]
 driver=sha(__file__)
 with a.compile_lock.open('a+')as lock:
  print('Waiting for canonical native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
  # A changed driver also cancels an obsolete queued run before compilation.
  if driver!=sha(__file__):raise SystemExit('Driver changed while queued; restart.')
  before=sources();baseline_sha=sha(a.baseline_header)if a.baseline_header else sha(ROOT/'patches/native-transports117.patch')
  if a.skip_build:
   old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['commands']==commands and old['baselineHeaderSha256']==baseline_sha,'Stale AI build inputs'
   for n,_ in targets:assert old['binarySha256'][n]==sha(out/('native-transports117-'+n)),'Stale AI binary'
  else:
   if True:
    clone=targets[-1][1];clone.mkdir(parents=True,exist_ok=True)
    for directory in ('native','native-engine','vendor'):shutil.copytree(ROOT/directory,clone/directory,dirs_exist_ok=True)
    (clone/'tests').mkdir(exist_ok=True)
    for name in ('native_transports117.cpp','native_ums_integration89.cpp'):shutil.copy2(ROOT/'tests'/name,clone/'tests'/name)
    if a.baseline_header:shutil.copy2(a.baseline_header,clone/'native-engine/web/campaign_ai.h')
    else:subprocess.run(['patch','-R','-p1','--batch','-i',str(ROOT/'patches/native-transports117.patch')],cwd=clone/'native-engine',check=True)
    save=clone/'native/save_state.h';current=save.read_text();candidate='v.phase>=0&&v.phase<=2&&(v.phase!=2||v.build_type>=0)';assert current.count(candidate)==1;save.write_text(current.replace(candidate,'v.phase>=0&&v.phase<=1'))
   for i,cmd in enumerate(commands):
    steps.append(run('compile-'+str(i),cmd))
    if steps[-1]['exitCode']:return 1
   if before!=sources():raise SystemExit('Sources changed during compilation; repeat after freeze.')
   receipt.write_text(json.dumps(dict(sourceSha256=before,commands=commands,baselineHeaderSha256=baseline_sha,binarySha256={n:sha(out/('native-transports117-'+n))for n,_ in targets}),indent=2)+'\n')
 inputs={str(x.resolve()):sha(x)for x in [*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],out/'fixtures/gameplay113-stopped.scx']}
 if a.baseline_header:inputs[str(a.baseline_header.resolve())]=baseline_sha
 runs=[run(n,[out/('native-transports117-'+n),a.data.resolve(),out/'fixtures/gameplay113-stopped.scx',n],900)for n,_ in targets]
 after=sources();stable=before==after;unchanged=all(sha(k)==v for k,v in inputs.items());passed=stable and unchanged and all(r['exitCode']==0 and r['summary'].get('passed')is True for r in runs)
 report=dict(build=117,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceSha256=before,sourcesAfter=after,sourceUnchangedDuringRun=stable,inputSha256=inputs,callerInputsUnchangedDuringRun=unchanged,binarySha256={n:sha(out/('native-transports117-'+n))for n,_ in targets},commands=commands,steps=steps,runs=runs,scope='Real native transport evasion, actual loading and unloading, destroyed passenger cleanup, safe town choice, active-order/cargo/queue preservation and 240-frame save continuation on all native difficulties and transport races. Negative control reverses native-transports117.patch and the single phase2 save-validator change in a separate copy of the same engine source.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
