#!/usr/bin/env python3
"""Reproduce three core faults with production command paths and caller-owned MPQs."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--output',type=Path,default=ROOT/'build-native/core159/verified');p.add_argument('--control-only',action='store_true');p.add_argument('--resume',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);steps=[]
 def run(label,args,cwd=ROOT,allowed=False,timeout=1800):
  log=out/(label+'.log');t=time.monotonic()
  with log.open('w')as stream:r=subprocess.run(list(map(str,args)),cwd=cwd,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
  s=log.read_text();steps.append(dict(name=label,exitCode=r.returncode,seconds=round(time.monotonic()-t,3),logSha256=sha(log)));print(label,r.returncode,flush=True)
  if r.returncode and not allowed:raise RuntimeError(s[-6000:])
  return r.returncode,s
 patch=ROOT/'patches/native-core159.patch';tracked=[Path(__file__),ROOT/'tests/native_core159.cpp',ROOT/'tests/native_ums_triggers89.cpp',ROOT/'tests/create_ai_teams115.py',ROOT/'tests/create_ums_fixtures89.py',patch]
 sources={str(f.relative_to(ROOT)):sha(f)for f in tracked};assets={n:sha(a.data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 run('create-map',['python3',ROOT/'tests/create_ai_teams115.py','--output-dir',out/'maps'])
 work=out/'runtime';alias=work/'app/src/main/assets/native/weave.scx';alias.parent.mkdir(parents=True,exist_ok=True)
 if alias.exists()or alias.is_symlink():alias.unlink()
 alias.symlink_to(out/'maps/ai-teams115-4.scx')
 old=out/'baseline-tree';receipt=out/'control-receipt159.json'
 origins={str(f.relative_to(ROOT)):sha(f)for d in ['native-engine','native','vendor']for f in (ROOT/d).rglob('*')if f.is_file()and f.suffix in ['.c','.h','.cpp','.hpp','.inc']}
 builds={};results={}
 if a.resume:
  prior=json.loads(receipt.read_text())
  assert prior['sourceSha256']==sources and prior['privateDataSha256']==assets,'Control test inputs changed'
  assert prior['originSourceSha256']==origins,'Production changed since control snapshot; rebuild control without --resume'
  builds=prior['builds'];results=prior['results'];steps=prior['steps']+steps
  assert all(sha(n)==h for n,h in builds['baseline']['sourceSha256'].items()),'Control sources changed'
  assert sha(out/'core159-baseline')==builds['baseline']['executableSha256'],'Control binary changed'
  for n,h in builds['baseline']['preprocessedSha256'].items():assert sha(out/n)==h,'Control preprocessed input changed'
 else:
  for d in ['native-engine','native','vendor']:shutil.copytree(ROOT/d,old/d,dirs_exist_ok=True)
  (old/'tests').mkdir(exist_ok=True)
  for f in ['native_core159.cpp','native_ums_triggers89.cpp']:shutil.copy2(ROOT/'tests'/f,old/'tests'/f)
  assert all(sha(ROOT/n)==h for n,h in origins.items()),'Production changed during control snapshot'
  run('reverse-fixes',['patch','--batch','-R','-p1','-i',patch],cwd=old/'native-engine')
 for name,tree in ([('candidate',ROOT)]if a.resume else [('baseline',old),('candidate',ROOT)]):
  cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(tree/'native-engine'/d)for d in ['','ui','web']]]
  units=[tree/'tests/native_core159.cpp',tree/'native/generated/wasm_backend.cpp'];bound={}
  deps=subprocess.check_output([cxx,*flags,'-MM',*map(str,units)],cwd=ROOT,text=True)
  for line in deps.replace('\\\n',' ').splitlines():
   for n in shlex.split(line.partition(':')[2]):
    f=Path(n);f=f if f.is_absolute()else ROOT/f
    if f.is_file():bound[str(f.resolve())]=sha(f)
  for f in (tree/'vendor/libsmacker').glob('*'):
   if f.is_file()and f.suffix in ['.c','.h']:bound[str(f.resolve())]=sha(f)
  translated=[]
  for i,unit in enumerate(units):
   target=out/f'{name}{i}.ii';run(f'{name}-preprocess{i}',[cxx,*flags,'-E',unit,'-o',target]);translated.append(target)
  obj=out/f'{name}-smacker.o';run(name+'-smacker',['gcc','-O2','-c',tree/'vendor/libsmacker/smacker.c','-o',obj])
  exe=out/f'core159-{name}';run(name+'-compile',['flock','/tmp/stardroid-compile159-secondary.lock',cxx,'-std=c++17','-O1','-g0','-pthread',*translated,obj,'-o',exe])
  assert all(sha(n)==h for n,h in bound.items()),'Source changed during compilation; rerun against final source'
  builds[name]=dict(sourceSha256=bound,preprocessedSha256={x.name:sha(x)for x in translated},executableSha256=sha(exe))
  code,text=run(name+'-run',[exe,a.data.resolve()],cwd=work,allowed=name=='baseline')
  result=json.loads(next(x[7:]for x in text.splitlines()if x.startswith('RESULT ')));results[name]=dict(exitCode=code,result=result,output=text)
  if name=='baseline':
   assert result['failures']==3,'All three old defects must reproduce'
   receipt.write_text(json.dumps(dict(sourceSha256=sources,privateDataSha256=assets,originSourceSha256=origins,builds=builds,results=results,steps=steps),indent=2)+'\n')
   if a.control_only:return
  assert all(sha(ROOT/n)==h for n,h in origins.items()),'Production changed since control snapshot'
 assert results['baseline']['result']['failures']==3,'All three old defects must reproduce'
 assert results['candidate']['result']['failures']==0
 assert all(sha(n)==h for n,h in builds['candidate']['sourceSha256'].items()),'Production sources changed during tests'
 assert all(sha(ROOT/n)==h for n,h in sources.items())
 assert all(sha(a.data/n)==h for n,h in assets.items())
 report=dict(build=159,passed=True,controlOriginSourceSha256=origins,sourceSha256=sources,privateDataSha256=assets,fixtureSha256=sha(out/'maps/ai-teams115-4.scx'),builds=builds,results=results,steps=steps,
  scope='Production native engine with original external unit data and generated flat map: actual Drone construction and Nydus exit commands, cancellation and refund; transport unload commands, 36 transport/passenger/boundary combinations; four directional short-contour checks and actual SCV welding retry/RNG state. Save/checkpoint command replay compares every frame of lockstep state hashes.',
  limits=['No physical Android or original closed-source executable comparison.','Contour inputs are deliberately injected synthetic geometry into the real movement algorithm.','Checkpoint command replay is not an external retail .rep compatibility certification.'])
 (ROOT/'validation/core159.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
