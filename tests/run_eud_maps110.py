#!/usr/bin/env python3
"""Original Vulture wave and UnderTower Round1 acceptance, with persistence."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse,datetime,hashlib,json,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
MANIFEST=ROOT/'tests/eud_uploaded109_sources.json'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
 suff={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
 files=sorted(p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file() and p.suffix in suff)
 files += [Path(__file__),MANIFEST,ROOT/'tests/native_eud_maps110.cpp',ROOT/'tests/native_ums_integration89.cpp']
 return {str(p.relative_to(ROOT)):sha(p) for p in files}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--maps',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/maps110');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-maps110.json');p.add_argument('--skip-build',action='store_true');p.add_argument('--house-diagnostic',action='store_true');p.add_argument('--jobs',type=int,choices=(1,2),default=2);a=p.parse_args();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-eud-maps110';pin=out/'sources.json';before=sources();steps=[]
 def run(name,cmd,cwd=None):
  log=out/(name+'.log');t=time.monotonic();cwd=cwd or ROOT;cwd.mkdir(parents=True,exist_ok=True)
  with log.open('w') as f:
   try:code=subprocess.run(list(map(str,cmd)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=3600).returncode
   except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
  summaries=[json.loads(s[7:]) for s in log.read_text(errors='replace').splitlines() if s.startswith('RESULT ')]
  row=dict(name=name,exitCode=code,seconds=round(time.monotonic()-t,3),log=str(log),logSha256=sha(log),summary=summaries[-1] if summaries else {});print(name,code,flush=True);return row
 plan=[('under',0,0,3000),('vulture',5,0,1200)]+([('house',4,1,1600)] if a.house_diagnostic else [])
 manifest={x['index']:x for x in json.loads(MANIFEST.read_text())};paths={}
 for script,idx,solo,frames in plan:
  x=manifest[idx];path=(a.maps/x['filename']).resolve();assert path.stat().st_size==x['size'] and sha(path)==x['sha256'];paths[script]=path
 inputs={str(p.resolve()):sha(p) for p in [*paths.values(),*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]};ok=True
 if a.skip_build:
  old=json.loads(pin.read_text());assert old['sources']==before and old['binary']==sha(exe)
 else:
  steps.append(run('smacker',['flock',a.compile_lock.resolve(),'gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']));ok=steps[-1]['exitCode']==0
  if ok:steps.append(run('compile',['flock',a.compile_lock.resolve(),'g++','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],ROOT/'tests/native_eud_maps110.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe]));ok=steps[-1]['exitCode']==0
  if ok:pin.write_text(json.dumps(dict(sources=before,binary=sha(exe)),indent=2)+'\n')
 binary=sha(exe) if exe.exists() else None;rows=[]
 def context(t):
  script,idx,solo,frames,timing=t;name=script+('-classic' if timing==1 else '-modern');r=run(name,[exe,a.data.resolve(),paths[script],solo,timing,frames,script],out/(name+'-cwd'));r.update(script=script,index=idx,originalMapSha256=manifest[idx]['sha256'],timingProfile=timing,solo=bool(solo),diagnosticOnly=script=='house');return r
 if ok:
  with ThreadPoolExecutor(max_workers=a.jobs) as pool:rows=list(pool.map(context,[(s,i,o,f,t) for s,i,o,f in plan for t in (1,2)]))
 stable=before==sources() and binary==(sha(exe) if exe.exists() else None);unchanged=all(sha(p)==h for p,h in inputs.items());required=[r for r in rows if not r['diagnosticOnly']]
 passed=ok and stable and unchanged and len(required)==4 and all(r['exitCode']==0 and r['summary'].get('engineVersion')==110 and r['summary'].get('passed')==1 and r['summary'].get('saveContinuationVerified') is True and r['summary'].get('replayVerified') is True for r in required)
 report=dict(build=110,passed=passed,sourceSha256=before,inputSha256=inputs,binary=str(exe),binarySha256=binary,sourcesUnchangedDuringRun=stable,originalInputsUnchangedDuringRun=unchanged,runs=rows,buildSteps=steps,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),fullPlaythrough=False,limits=['Original archives and compiled trigger payloads are unchanged.','UnderTower Round1 is a longer acceptance scope, not a new feature or full win; tower purchases remain separately unverified.','Vulture verifies its authored first60-Zealot wave and existing chooser/driving.','Optional House route is diagnostic, is not required for gate success, and is not a compatibility claim unless its own result passes.','Authored multiplayer peers remain idle; no physical-phone or radio testing.'])
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps(dict(passed=passed,requiredContexts=len(required))));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
