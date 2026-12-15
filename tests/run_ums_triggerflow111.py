#!/usr/bin/env python3
"""Validate ordinary/EUD trigger result settlement against pinned retail witnesses."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 suff={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 files=sorted(p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suff)
 files += [Path(__file__),ROOT/'tests/native_ums_triggerflow111.cpp',ROOT/'tests/native_ums_triggers89.cpp',ROOT/'tests/inspect_triggerflow111.py',ROOT/'tests/create_ums_triggerflow111.py',ROOT/'tests/create_eud_vm95.py',ROOT/'tests/create_ums_fixtures89.py']
 return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--reference-exe',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/triggerflow111');p.add_argument('--report',type=Path,default=ROOT/'validation/ums-triggerflow111.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-ums-triggerflow111';pin=out/'sources.json';before=sources();steps=[]
 def run(name,cmd):
  log=out/(name+'.log');t=time.monotonic()
  with log.open('w') as f:r=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT)
  summaries=[json.loads(s[7:]) for s in log.read_text(errors='replace').splitlines() if s.startswith('RESULT ')]
  row=dict(name=name,command=list(map(str,cmd)),exitCode=r.returncode,seconds=round(time.monotonic()-t,3),log=str(log),logSha256=sha(log),summary=summaries[-1] if summaries else {});steps.append(row);print(name,r.returncode,flush=True);return r.returncode==0
 inputs={str(p.resolve()):sha(p) for p in [a.reference_exe,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],ROOT/'app/src/main/assets/native/weave.scx']}
 reference=out/'reference.json';ok=run('reference',['python3',ROOT/'tests/inspect_triggerflow111.py','--exe',a.reference_exe.resolve(),'--output',reference])
 if a.skip_build:
  old=json.loads(pin.read_text());assert old['sources']==before and old['binary']==sha(exe)
 else:
  ok=ok and run('smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
  ok=ok and run('compile',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_ums_triggerflow111.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
  if ok:pin.write_text(json.dumps(dict(sources=before,binary=sha(exe)),indent=2)+'\n')
 binary=sha(exe) if exe.exists() else None
 if ok:ok=run('fixtures',['python3',ROOT/'tests/create_ums_triggerflow111.py','--output',out/'fixtures'])
 fixtures={str(p):sha(p) for p in sorted((out/'fixtures').glob('*.scx'))}
 if ok:ok=run('triggerflow',[exe,a.data.resolve(),out/'fixtures'])
 summary=steps[-1]['summary'];stable=before==sources() and exe.exists() and binary==sha(exe);unchanged=all(sha(p)==h for p,h in {**inputs,**fixtures}.items());passed=ok and stable and unchanged and len(fixtures)==6 and summary.get('engineVersion')==111 and summary.get('passed') is True
 report=dict(build=111,passed=passed,sourceSha256=before,inputSha256=inputs,fixtureSha256=fixtures,binary=str(exe),binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,reference= json.loads(reference.read_text()) if reference.exists() else None,steps=steps,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),scope='Actual ordinary and EUD flag2 continued-game results, result precedence/yield, original participant settlement, actual EUD yielded-result cursor/save/replay, continued pointer/chat/recipient/queued-command input and save/drop with settled-result rejection controls, map-authored save continuation and exact replay in both timing profiles; retained ordinary UMS counters, counts, properties, hangars, combat accounting, scheduler, waits and countdown checks.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=passed,checks=summary.get('checks'))));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
