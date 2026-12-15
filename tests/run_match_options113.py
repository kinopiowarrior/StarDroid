#!/usr/bin/env python3
"""Source-bound real native match options: commands, saves, replay and peer agreement."""
from pathlib import Path
import argparse, datetime, fcntl, hashlib, json, os, subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb') as f:
  for b in iter(lambda:f.read(1<<20),b''):h.update(b)
 return h.hexdigest()
def sources():
 suffix={'.h','.hpp','.hxx','.c','.cc','.cpp','.cxx','.inc','.ipp','.inl','.def'}
 files=[p for d in ('native-engine','native','vendor')for p in (ROOT/d).rglob('*')if p.is_file()and p.suffix in suffix]
 files += [ROOT/n for n in ('tests/run_match_options113.py','tests/native_match_options113.cpp','tests/native_ums_integration89.cpp','tests/create_match_options113.py','tests/create_ums_fixtures89.py','scripts/rebuild_mission_mpq.py','patches/native-match-options113.patch','app/src/main/assets/native/weave.scx')]
 return {str(p.relative_to(ROOT)):sha(p)for p in sorted(set(files))}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--compile-lock',type=Path,default=ROOT.parent/'private/native-compile.lock');p.add_argument('--report',type=Path,default=ROOT/'validation/match-options113.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=ROOT/'build-native/match-options113';out.mkdir(parents=True,exist_ok=True);fixture=out/'match-options113.scx'
 subprocess.run(['python3',str(ROOT/'tests/create_match_options113.py'),'--output',str(fixture)],check=True)
 exe=out/'native-match-options113';receipt=out/'compiled-inputs113.json';driver=sha(__file__)
 commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],[os.environ.get('CXX','g++'),'-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],str(ROOT/'tests/native_match_options113.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exe)]]
 a.compile_lock.parent.mkdir(parents=True,exist_ok=True)
 with a.compile_lock.open('a+')as lock:
  print('Waiting for native compile lock',flush=True);fcntl.flock(lock,fcntl.LOCK_EX)
  if driver!=sha(__file__):raise SystemExit('Driver changed while queued; restart.')
  before=sources();inputs={str(x.resolve()):sha(x)for x in [*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],fixture]}
  if a.skip_build:
   old=json.loads(receipt.read_text());assert old['sourceSha256']==before and old['binarySha256']==sha(exe)and old['commands']==commands,'Stale match-options binary'
  else:
   for i,cmd in enumerate(commands):
    log=out/('compile-'+str(i)+'.log')
    with log.open('w')as f:r=subprocess.run(cmd,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=3600)
    if r.returncode:print(log.read_text()[-7000:]);return 1
   if before!=sources():raise SystemExit('Native sources changed during compilation; rerun after freeze.')
   receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),commands=commands),indent=2)+'\n')
 cmd=[str(exe),str(a.data.resolve()),str(fixture)]
 r=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,timeout=900);print(r.stdout+r.stderr,end='',flush=True)
 after=sources();stable=before==after;inputstable=all(sha(k)==v for k,v in inputs.items());passed=r.returncode==0 and stable and inputstable
 report=dict(build=113,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),passed=passed,sourceSha256=before,sourcesAfter=after,sourceUnchangedDuringRun=stable,callerInputsUnchangedDuringRun=inputstable,inputSha256=inputs,binary=str(exe),binarySha256=sha(exe),buildSkipped=a.skip_build,buildCommands=commands,command=cmd,exitCode=r.returncode,stdout=r.stdout,stderr=r.stderr,scope='Actual native immutable match rules, all16 masks/3races, starting worker resource delivery, UMS idle-order protection, smart casting/energy/queued orders, save identity, recording/playback/seek and independent peer views. No physical Android networking claim.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
