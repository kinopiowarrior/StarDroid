#!/usr/bin/env python3
"""Actual native AI regressions with an exact patch-off control, using local MPQs."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--report',type=Path,default=ROOT/'validation/ai140.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();assert not out.is_relative_to(ROOT),'Keep private builds outside the deliverable';out.mkdir(parents=True,exist_ok=True)
 steps=[];cxx=os.environ.get('CXX','g++')
 def run(name,args,cwd=ROOT,timeout=900):
  at=time.monotonic();log=out/(name+'.log')
  with log.open('w')as f:r=subprocess.run(list(map(str,args)),cwd=cwd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
  text=log.read_text();row={'name':name,'seconds':round(time.monotonic()-at,3),'exitCode':r.returncode,'logSha256':sha(log)};steps.append(row);print(name,'PASS'if r.returncode==0 else'FAIL',flush=True)
  if r.returncode:raise RuntimeError(text[-6000:])
  return text
 scoped=['tests/native_ai140.cpp','tests/run_ai140.py','tests/native_ums_integration89.cpp','tests/create_gameplay113.py','tests/create_ums_fixtures89.py','patches/native-ai140.patch','native-engine/web/campaign_ai.h','native/replay.h','native/save_state.h']
 before={n:sha(ROOT/n)for n in scoped}
 run('fixtures',['python3',ROOT/'tests/create_gameplay113.py','--output-dir',out/'fixtures'])
 inputs={str((a.data/n).resolve()):sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq','StarCraft.mpq']}
 inputs[str(out/'fixtures/gameplay113-stopped.scx')]=sha(out/'fixtures/gameplay113-stopped.scx')
 receipt=out/'compiled140.json';compiled={};preprocessed={};binaries={}
 if a.skip_build:
  old=json.loads(receipt.read_text());assert old['sourceSha256']==before,'Changed test or AI inputs'
  compiled=old['compiledSourceSha256'];preprocessed=old['preprocessedSha256'];binaries=old['binarySha256']
  assert all(sha(ROOT/n)==h for n,h in compiled.items()),'Changed native inputs'
  assert all(sha(out/n)==h for n,h in preprocessed.items()),'Changed immutable translation units'
  assert all(sha(out/n)==h for n,h in binaries.items()),'Changed native test binary'
 else:
  baseline=out/'patch-off';baseline.mkdir(exist_ok=True)
  for directory in ['native','native-engine','vendor']:shutil.copytree(ROOT/directory,baseline/directory,dirs_exist_ok=True)
  (baseline/'tests').mkdir(exist_ok=True)
  for name in ['native_ai140.cpp','native_ums_integration89.cpp']:shutil.copy2(ROOT/'tests'/name,baseline/'tests'/name)
  run('reverse-patch',['patch','-R','-p1','--batch','-i',ROOT/'patches/native-ai140.patch'],cwd=baseline/'native-engine')
  for name,root in [('candidate',ROOT),('baseline',baseline)]:
   flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(root/'native-engine'/n)for n in ('','ui','web')]]
   units=[root/'tests/native_ai140.cpp',root/'native/generated/wasm_backend.cpp'];translated=[]
   raw=run(name+'-dependencies',[cxx,*flags,'-MM',*units])
   if name=='candidate':
    for line in raw.replace('\\\n',' ').splitlines():
     for n in shlex.split(line.partition(':')[2]):
      q=(ROOT/n).resolve()
      if q.is_relative_to(ROOT):compiled[str(q.relative_to(ROOT))]=sha(q)
   for i,u in enumerate(units):
    dest=out/(name+str(i)+'.ii');run(name+'-preprocess'+str(i),[cxx,*flags,'-E',u,'-o',dest]);translated.append(dest);preprocessed[dest.name]=sha(dest)
   run(name+'-smacker',['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/(name+'-smacker.o')])
   exe=out/('ai140-'+name);run(name+'-compile',[cxx,'-std=c++17','-O1','-g0','-pthread',*translated,out/(name+'-smacker.o'),'-o',exe]);binaries[exe.name]=sha(exe)
  assert before=={n:sha(ROOT/n)for n in scoped},'AI/test changed during compile'
  assert all(sha(ROOT/n)==h for n,h in compiled.items()),'Native source changed during preprocessing'
  receipt.write_text(json.dumps({'sourceSha256':before,'compiledSourceSha256':compiled,'preprocessedSha256':preprocessed,'binarySha256':binaries},indent=2)+'\n')
 results={};preserved={}
 for name in ['candidate','baseline']:
  output=run(name+'-run',[out/('ai140-'+name),a.data.resolve(),out/'fixtures/gameplay113-stopped.scx',name])
  preserved[name]=[x for x in output.splitlines()if x.startswith('PRESERVED ')]
  rows=[json.loads(x[7:])for x in output.splitlines()if x.startswith('RESULT ')];assert rows and rows[-1]['passed'];results[name]=rows[-1]
 assert len(preserved['candidate'])==7 and preserved['candidate']==preserved['baseline'],'Original or campaign simulation differs from patch-off'
 assert before=={n:sha(ROOT/n)for n in scoped},'AI/test changed during validation'
 assert all(sha(ROOT/n)==h for n,h in compiled.items()),'Native source changed during validation'
 assert all(sha(n)==h for n,h in inputs.items()),'Caller assets changed'
 report={'passed':True,'build':140,'sourceSha256':before,'compiledSourceSha256':compiled,'inputSha256':inputs,'preprocessedSha256':preprocessed,'binarySha256':binaries,'steps':steps,'results':results,'preservedAuthoredStates':preserved['candidate'],'sourceUnchangedDuringRun':True,'physicalAndroidTested':False,'scope':'Exact AI patch-off negative control and actual native actions: paid Ventral Sacs reservation, deployed Ghost starvation, paid abandoned SCV construction recovery, Normal two-carrier request and real two-Overlord island delivery, 30,000-frame resource-paid Normal Terran production, all24 race/difficulty/expansion startup combinations, exact patch-off identity for all six Original profiles plus imported campaign104, authored transport-disable boundaries and deterministic save continuation. Uses caller-owned archives and a generated CC0 fixture; no physical phone claim.'}
 a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
