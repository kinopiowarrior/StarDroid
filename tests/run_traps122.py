#!/usr/bin/env python3
"""Run original-asset trap rendering/lifecycle tests; never package game data."""
import argparse,fcntl,hashlib,json,os,subprocess,time
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for n in ('stardat','broodat','patch','broodwar'):p.add_argument('--'+n,type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/traps122-regression');p.add_argument('--report',type=Path,default=ROOT/'validation/traps122.json');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True)
 sources=[Path(__file__),ROOT/'tests/native_traps122.cpp',ROOT/'scripts/prepare_native.py',ROOT/'patches/native-traps122.patch',ROOT/'app/src/main/assets/native/weave.scx']
 for d in ('native-engine','native','vendor/libsmacker'):sources += [f for f in (ROOT/d).rglob('*') if f.is_file() and f.suffix in ('.h','.cpp','.c')]
 bound={str(f.relative_to(ROOT)):sha(f) for f in sorted(set(sources))};steps=[];exe=out/'native-traps122';smacker=out/'smacker.o'
 def run(name,cmd):
  start=time.monotonic();r=subprocess.run([str(x) for x in cmd],capture_output=True,text=True,errors="replace");steps.append(dict(name=name,seconds=round(time.monotonic()-start,3),exitCode=r.returncode,output=r.stdout+r.stderr));print(r.stdout+r.stderr,flush=True);return r.returncode==0
 with (ROOT.parent/'native122-compile.lock').open('w') as lock:
  fcntl.flock(lock,fcntl.LOCK_EX)
  ok=run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',smacker])
  if ok:ok=run('compile-native',['g++','-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')],ROOT/'tests/native_traps122.cpp',ROOT/'native/generated/wasm_backend.cpp',smacker,'-o',exe])
 if ok:ok=run('original-trap-regressions',[exe,a.stardat.resolve(),a.broodat.resolve(),a.patch.resolve(),a.broodwar.resolve(),ROOT/'app/src/main/assets/native/weave.scx',out])
 result={}
 for step in steps:
  for line in step['output'].splitlines():
   if line.startswith('RESULT '):result=json.loads(line[7:])
 stable=bound=={n:sha(ROOT/n) for n in bound};ok=ok and stable and result.get('passed',False)
 report=dict(version='1.5.2',build=122,passed=ok,sourceSha256=bound,sourcesUnchangedDuringRun=stable,inputArchiveSha256={n:sha(getattr(a,n)) for n in ('stardat','broodat','patch','broodwar')},steps=steps,result=result,limits=['Host-native renderer and simulation use original external game archives; no physical Android device test.','Mission screenshot locations and six synthetic original-data trap lifecycle placements are exercised; not a full campaign playthrough.','PNG/PPM captures and extracted game data remain excluded from source release.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'passed':ok,'report':str(a.report)}));return 0 if ok else 1
if __name__=='__main__':raise SystemExit(main())
