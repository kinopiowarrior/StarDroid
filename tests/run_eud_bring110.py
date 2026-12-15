#!/usr/bin/env python3
"""Validate retail same-pass Bring behavior in the current native engine."""
from pathlib import Path
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 suff={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 files=sorted(p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suff)
 files += [Path(__file__),ROOT/'tests/native_eud_bring110.cpp',ROOT/'tests/native_ums_triggers89.cpp',ROOT/'tests/inspect_bring_reference110.py']
 return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--reference-exe',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/bring110');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-bring110.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-eud-bring110';pin=out/'sources.json';before=sources();steps=[]
 def run(name,cmd):
  log=out/(name+'.log');t=time.monotonic()
  with log.open('w') as f:r=subprocess.run(list(map(str,cmd)),cwd=ROOT,stdout=f,stderr=subprocess.STDOUT)
  summaries=[json.loads(s[7:]) for s in log.read_text(errors='replace').splitlines() if s.startswith('RESULT ')]
  row=dict(name=name,exitCode=r.returncode,seconds=round(time.monotonic()-t,3),log=str(log),logSha256=sha(log),summary=summaries[-1] if summaries else {});steps.append(row);print(name,r.returncode,flush=True);return r.returncode==0
 inputs={str(p.resolve()):sha(p) for p in [a.reference_exe,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')],ROOT/'app/src/main/assets/native/weave.scx']}
 reference=out/'reference.json';ok=run('reference',['python3',ROOT/'tests/inspect_bring_reference110.py','--exe',a.reference_exe.resolve(),'--output',reference])
 if a.skip_build:
  old=json.loads(pin.read_text());assert old['sources']==before and old['binary']==sha(exe)
 else:
  ok=ok and run('smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
  ok=ok and run('compile',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_eud_bring110.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
  if ok:pin.write_text(json.dumps(dict(sources=before,binary=sha(exe)),indent=2)+'\n')
 binary=sha(exe) if exe.exists() else None
 if ok:ok=run('bring',[exe,a.data.resolve()])
 summary=steps[-1]['summary'];stable=before==sources() and binary==sha(exe);unchanged=all(sha(p)==h for p,h in inputs.items());passed=ok and stable and unchanged and summary.get('engineVersion')==110 and summary.get('passed') is True
 report=dict(build=110,passed=passed,sourceSha256=before,inputSha256=inputs,binary=str(exe),binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,reference= json.loads(reference.read_text()) if reference.exists() else None,steps=steps,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),scope='Shared pending-death Bring consumer; same-pass Kill vs Remove, location recount, next simulation retirement, save/restore and owner/hidden/hallucination/inverted filters. No Command count contract change.')
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=passed,checks=summary.get('checks'))));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
