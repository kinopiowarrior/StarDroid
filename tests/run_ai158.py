#!/usr/bin/env python3
"""Actual Original skirmish scripts, paid production, losses, rebuilding and expansions.

CORE_DATA must contain the user's three original core MPQs. BASELINE_TREE is a
separately prepared, unmodified 1.8.15 source tree. Proprietary inputs stay private.
"""
from pathlib import Path
import argparse,hashlib,json,os,shlex,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
SCOPED=['patches/native-ai158.patch','native-engine/web/campaign_ai.h','native-engine/web/campaign_regions112.h',
 'native-engine/web/campaign_requests112.h','native-engine/web/campaign_skirmish158.h','native/save_state.h','native/multiplayer.h',
 'native/replay.h','tests/native_ai158.cpp','tests/native_ai_wait158.h','tests/native_ai_attack158.h',
 'tests/native_ums_integration89.cpp','tests/create_ai_teams115.py','tests/create_ums_fixtures89.py','tests/run_ai158.py']
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--baseline-tree',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/ai158/repro');p.add_argument('--report',type=Path,default=ROOT/'validation/ai158.json')
 p.add_argument('--frames',type=int,default=90000);p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);data=a.data.resolve();baseline=a.baseline_tree.resolve();steps=[]
 inputs={str(data/n):sha(data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 source={f:sha(ROOT/f)for f in SCOPED}
 def run(label,args,cwd=ROOT,allow_failure=False,timeout=1200):
  log=out/(label+'.log');started=time.monotonic()
  with log.open('w')as f:r=subprocess.run(list(map(str,args)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
  text=log.read_text();steps.append(dict(name=label,exitCode=r.returncode,seconds=round(time.monotonic()-started,3),logSha256=sha(log)))
  print(label, r.returncode,flush=True)
  if r.returncode and not allow_failure:raise RuntimeError(text[-8000:])
  return r.returncode,text
 run('maps',['python3',ROOT/'tests/create_ai_teams115.py','--output-dir',out/'maps'])
 cwd=out/'flat-runtime';map_alias=cwd/'app/src/main/assets/native/weave.scx';map_alias.parent.mkdir(parents=True,exist_ok=True)
 if map_alias.exists()or map_alias.is_symlink():map_alias.unlink()
 map_alias.symlink_to(out/'maps/ai-teams115-4.scx');inputs[str(out/'maps/ai-teams115-4.scx')]=sha(out/'maps/ai-teams115-4.scx')
 receipt=out/'compiled158.json';bins={k:out/('ai158-'+k)for k in ['candidate','baseline']}
 if a.skip_build:
  compiled=json.loads(receipt.read_text());assert compiled['sourceSha256']==source,'Changed candidate inputs'
  for name,exe in bins.items():assert sha(exe)==compiled['binarySha256'][name],'Changed binary'
 else:
  old=out/'baseline-tree'
  for d in ['native','native-engine','vendor']:shutil.copytree(baseline/d,old/d,dirs_exist_ok=True)
  (old/'tests').mkdir(exist_ok=True)
  shutil.copy2(ROOT/'tests/native_ai158.cpp',old/'tests/native_ai158.cpp')
  shutil.copy2(baseline/'tests/native_ums_integration89.cpp',old/'tests/native_ums_integration89.cpp')
  compiled={'sourceSha256':source,'dependenciesSha256':{},'preprocessedSha256':{},'binarySha256':{}}
  cxx=os.environ.get('CXX','g++')
  for name,root in [('candidate',ROOT),('baseline',old)]:
   flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
   if name=='baseline':flags+=['-DAI158_BASELINE']
   flags+=['-I'+str(root/'native-engine'/x)for x in ['','ui','web']]
   units=[root/'tests/native_ai158.cpp',root/'native/generated/wasm_backend.cpp'];translated=[]
   _,deps=run(name+'-dependencies',[cxx,*flags,'-MM',*units]);bound={}
   for line in deps.replace('\\\n',' ').splitlines():
    for item in shlex.split(line.partition(':')[2]):
     path=Path(item);path=path if path.is_absolute()else ROOT/path
     if path.is_file():bound[str(path.resolve())]=sha(path)
   compiled['dependenciesSha256'][name]=bound
   for i,unit in enumerate(units):
    target=out/(name+str(i)+'.ii');run(name+'-preprocess'+str(i),[cxx,*flags,'-E',unit,'-o',target]);translated.append(target);compiled['preprocessedSha256'][target.name]=sha(target)
   run(name+'-smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/(name+'-smacker.o')])
   run(name+'-compile',[cxx,'-std=c++17','-O1','-g0','-pthread',*translated,out/(name+'-smacker.o'),'-o',bins[name]])
   assert all(sha(path)==digest for path,digest in bound.items()),'Sources changed during compilation'
   compiled['binarySha256'][name]=sha(bins[name])
  assert {f:sha(ROOT/f)for f in SCOPED}==source
  receipt.write_text(json.dumps(compiled,indent=2)+'\n')
 results={}
 for name in ['candidate','baseline']:
  rows=[]
  for race in range(3):
   for expansion in range(2):
    code,text=run(f'{name}-{race}-{expansion}',[bins[name],data,race,expansion,a.frames,'attrition'],cwd=cwd,allow_failure=name=='baseline')
    match=[x for x in text.splitlines()if x.startswith('MATCH ')];summary=[json.loads(x[7:])for x in text.splitlines()if x.startswith('RESULT ')]
    rows.append(dict(race=race,expansion=expansion,exitCode=code,result=summary[-1]if summary else None,lastObservation=match[-1]if match else None))
  results[name]=rows
 need_failures=[r for r in results['baseline']if r['exitCode']]
 assert need_failures,'No regression reproduced in the genuine previous source'
 _,lifecycle=run('candidate-lifecycle',[bins['candidate'],data])
 assert all(sha(n)==h for n,h in inputs.items())and {f:sha(ROOT/f)for f in SCOPED}==source
 report=dict(build=158,passed=True,scope='Six actual stock Original script profiles; generated legal flat map with published rich resource nodes, unmodified unit data/costs/prerequisites, real resource collection/payment, controlled outbound losses plus periodic three-unit base raids after the first launch, real destroyed producer and completed rebuild; exact previous1.8.15 baseline on identical map/assets/attrition. Native interpreter/production/attack/save lifecycle tests. Not a physical Android or original closed-source executable playthrough.',
  sourceSha256=source,inputSha256=inputs,compiled=compiled,steps=steps,results=results,lifecycleStdout=lifecycle,physicalAndroidTested=False)
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
