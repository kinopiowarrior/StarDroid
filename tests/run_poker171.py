#!/usr/bin/env python3
"""Source-bound Poker7.1.4/7.1.7 acceptance; strict bounded gameplay, no full-playthrough claim."""
import argparse, datetime, hashlib, json, subprocess, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
MAPS={'7.1.4':'9a527bf55b90ee0abcc0fd6644ee7243304fc2bbb93a5fbe6c590deb9df74d7f','7.1.7':'31a002795ad693351e3dcab301848b18a6aee8eafea023f4a7acb237dc8e8ba3'}
def sha(p):
 h=hashlib.sha256()
 with Path(p).open('rb') as f:
  for block in iter(lambda:f.read(1024*1024),b''):h.update(block)
 return h.hexdigest()
def sources():
 paths={p for d in ('native-engine','native','vendor') for p in (ROOT/d).rglob('*') if p.is_file()}
 paths.update(ROOT/p for p in ('tests/native_poker171.cpp','tests/run_poker171.py','tests/native_ums_integration89.cpp','patches/native-eud171.patch','scripts/prepare_native.py'))
 return {str(p.relative_to(ROOT)):sha(p) for p in sorted(paths)}
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--maps',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/poker171/final');p.add_argument('--probe-frames',type=int,default=18000);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 maps={version:a.maps/('[EUD]Poker Defense '+version+'.scx') for version in MAPS}
 for version,path in maps.items():
  if sha(path)!=MAPS[version]:p.error('Original Poker'+version+' map hash differs')
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);before=sources();inputs={str(x.resolve()):sha(x) for x in (*maps.values(),*(a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')))};binary=out/'native-poker171';receipt=out/'binary-sources.json';steps=[];runs=[];errors=[]
 def run(name,cmd):
  log=out/(name+'.log');start=time.monotonic()
  runtime=out/(name+'-runtime') if str(cmd[0])==str(binary) else ROOT
  runtime.mkdir(parents=True,exist_ok=True)
  with log.open('w') as f:r=subprocess.run(list(map(str,cmd)),cwd=runtime,stdout=f,stderr=subprocess.STDOUT,timeout=3600)
  row={'name':name,'command':list(map(str,cmd)),'exitCode':r.returncode,'seconds':round(time.monotonic()-start,2),'log':str(log),'logSha256':sha(log)};print(name,r.returncode,flush=True);return row
 try:
  if a.skip_build:
   old=json.loads(receipt.read_text());need={k:v for k,v in before.items() if k!='tests/run_poker171.py'};have={k:v for k,v in old['sources'].items() if k!='tests/run_poker171.py'}
   if need!=have or old['binarySha256']!=sha(binary):raise RuntimeError('Stale compiler receipt')
  else:
   steps.append(run('compile-smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o']))
   cc=ROOT/'.tools/android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++'
   steps.append(run('compile-native',[cc,'--target=x86_64-linux-gnu','-std=c++17','-O1','-g0','-rdynamic','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*('-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')),ROOT/'tests/native_poker171.cpp',ROOT/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',binary]))
   if any(s['exitCode'] for s in steps):raise RuntimeError('Compilation failed')
   if sources()!=before:raise RuntimeError('Sources changed during compilation')
   receipt.write_text(json.dumps({'sources':before,'binarySha256':sha(binary)},indent=2)+'\n')
  cases=[('counts','7.1.4',3),('acceptance','7.1.4',4800)]
  for version in MAPS:cases.extend((mode,version,frames) for mode,frames in [('wireframe',3),('hand' if version=='7.1.4' else 'first-hand',a.probe_frames),('probe',a.probe_frames)])
  def execute_case(case):
   mode,version,frames=case;name=version+'-'+mode
   row=run(name,[binary,a.data.resolve(),maps[version].resolve(),mode,frames]);results=[json.loads(s[7:]) for s in Path(row['log']).read_text().splitlines() if s.startswith('RESULT ')];row['summary']=results[-1] if len(results)==1 else {};row['mapVersion']=version;return row
  # Each process owns its complete world, in-memory saves/replays and runtime
  # directory. Original map/data archives are opened read-only.
  with ThreadPoolExecutor(max_workers=2) as pool:runs=list(pool.map(execute_case,cases))
  for row in runs:
   if row['exitCode'] or row['summary'].get('validationPassed') is not True:errors.append(row['name']+' failed')
 except (OSError,ValueError,KeyError,RuntimeError,subprocess.TimeoutExpired) as e:errors.append(str(e))
 stable=sources()==before and all(sha(x)==v for x,v in inputs.items())
 if not stable:errors.append('Sources or original assets changed during validation')
 required={r['name']:r for r in runs};passed=not errors and len(required)==8
 report={'build':171,'validationPassed':passed,'fullPlaythrough':False,'status':'bounded-startup-and-gameplay-verified' if passed else 'validation-incomplete','createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'sourceSha256':before,'inputSha256':inputs,'sourcesAndInputsUnchanged':stable,'originalMaps':{version:{'sha256':MAPS[version],'bytes':path.stat().st_size,'modified':False} for version,path in maps.items()},'steps':steps,'runs':runs,'errors':errors,'binarySha256':sha(binary) if binary.exists() else None,'binarySourceReceiptSha256':sha(receipt) if receipt.exists() else None,'physicalDeviceTested':False,'requiredMapSetting':'New Use Map Settings game; Modern timing; 64-bit wireframes ON; Continue after EUD errors OFF','settingAutomaticallySelected':True,'limitations':['Bounded host simulation is not a complete playthrough or Android-device acceptance.','Extended unattended probes end at the map-authored defeat or frame cap; neither is a completed playthrough.','Poker7.1.7 acceptance covers one actual hand and the first wave, not a cleared wave or round2.','Save/replay parity is checked through frame900, around the first hand only.','Kill slots9-12 are zero native counters; arbitrary persistent writes remain unsupported.','No Windows/native executable callbacks, ignored EUD errors, changed map data or forged trigger input.']}
 dest=ROOT/'validation/poker171.json';dest.write_text(json.dumps(report,indent=2)+'\n');print(json.dumps({'validationPassed':passed,'report':str(dest),'errors':errors}));return 0 if passed else 1
if __name__=='__main__':raise SystemExit(main())
