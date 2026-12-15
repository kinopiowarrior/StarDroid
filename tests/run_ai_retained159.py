#!/usr/bin/env python3
"""Retest the retained Original AI on build159; caller-owned core MPQs stay external."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True)
 p.add_argument('--output',type=Path,default=ROOT/'build-native/ai-retained159');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
 out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);data=a.data.resolve();steps=[]
 source={str(f.relative_to(ROOT)):sha(f)for f in [Path(__file__),ROOT/'tests/native_ai158.cpp',ROOT/'tests/create_ai_teams115.py',ROOT/'tests/create_ums_fixtures89.py']}
 inputs={str(data/n):sha(data/n)for n in ['StarDat.mpq','BrooDat.mpq','patch_rt.mpq']}
 inputs[str(ROOT/'app/src/main/assets/native/weave.scx')]=sha(ROOT/'app/src/main/assets/native/weave.scx')
 def run(label,args,cwd=ROOT,timeout=1800):
  log=out/(label+'.log');started=time.monotonic()
  with log.open('w')as stream:r=subprocess.run(list(map(str,args)),cwd=cwd,stdout=stream,stderr=subprocess.STDOUT,timeout=timeout)
  text=log.read_text();steps.append(dict(name=label,exitCode=r.returncode,seconds=round(time.monotonic()-started,3),logSha256=sha(log)))
  print(label,r.returncode,flush=True)
  if r.returncode:raise RuntimeError(text[-8000:])
  return text
 run('maps',['python3',ROOT/'tests/create_ai_teams115.py','--output-dir',out/'maps'])
 cwd=out/'runtime';alias=cwd/'app/src/main/assets/native/weave.scx';alias.parent.mkdir(parents=True,exist_ok=True)
 if alias.exists()or alias.is_symlink():alias.unlink()
 alias.symlink_to(out/'maps/ai-teams115-4.scx');inputs[str(out/'maps/ai-teams115-4.scx')]=sha(out/'maps/ai-teams115-4.scx')
 exe=out/'ai-retained159';receipt=out/'compiled159.json'
 if a.skip_build:
  compiled=json.loads(receipt.read_text());assert compiled['sourceSha256']==source,'Runner/fixture inputs changed'
  assert all(sha(f)==h for f,h in compiled['dependenciesSha256'].items()),'Compilation dependencies changed'
  assert sha(exe)==compiled['executableSha256'],'Compiled binary changed'
 else:
  cxx=os.environ.get('CXX','g++');flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/x)for x in ['','ui','web']]]
  units=[ROOT/'tests/native_ai158.cpp',ROOT/'native/generated/wasm_backend.cpp'];translated=[];bound={}
  deps=run('dependencies',[cxx,*flags,'-MM',*units])
  for line in deps.replace('\\\n',' ').splitlines():
   for item in shlex.split(line.partition(':')[2]):
    f=Path(item);f=f if f.is_absolute()else ROOT/f
    if f.is_file():bound[str(f.resolve())]=sha(f)
  for f in (ROOT/'vendor/libsmacker').glob('*'):
   if f.is_file()and f.suffix in ['.c','.h']:bound[str(f.resolve())]=sha(f)
  for i,unit in enumerate(units):
   target=out/f'candidate{i}.ii';run(f'preprocess{i}',[cxx,*flags,'-E',unit,'-o',target]);translated.append(target)
  obj=out/'smacker.o';run('smacker',['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',obj])
  run('compile',['flock','/tmp/stardroid-compile159-secondary.lock',cxx,'-std=c++17','-O1','-g0','-pthread',*translated,obj,'-o',exe])
  assert all(sha(f)==h for f,h in bound.items()),'Production sources changed during compilation'
  compiled=dict(sourceSha256=source,dependenciesSha256=bound,preprocessedSha256={x.name:sha(x)for x in translated},executableSha256=sha(exe))
  receipt.write_text(json.dumps(compiled,indent=2)+'\n')
 rows=[]
 for race in range(3):
  for expansion in range(2):
   text=run(f'match-{race}-{expansion}',[exe,data,race,expansion,90000,'attrition'],cwd=cwd)
   result=json.loads(next(x[7:]for x in text.splitlines()if x.startswith('RESULT ')))
   assert result['frames']==90000 and result['attacks']>=2 and result['depots']>=2 and result['lost']>0 and result['rebuilt']
   rows.append(dict(race=race,expansion=expansion,result=result))
 lifecycle=run('lifecycle',[exe,data])
 assert all(sha(f)==h for f,h in compiled['dependenciesSha256'].items()),'Production sources changed during test run'
 assert all(sha(ROOT/f)==h for f,h in source.items())and all(sha(f)==h for f,h in inputs.items())
 report=dict(build=159,passed=True,sourceSha256=source,inputSha256=inputs,compiled=compiled,steps=steps,results=rows,lifecycleStdout=lifecycle,
  scope='Retained build158 stock Original AI regression on integrated build159: three races in original/expansion mode, 90000 frames per profile, unmodified unit data/costs/prerequisites, actual resource income/payment and production, controlled army losses and raids, real destroyed producer/rebuild; interpreter/attack/save lifecycle suite.',
  limits=['Generated rich-resource map and invulnerable human opponent; controlled combat attrition, not an ordinary played match.','Candidate-only retained regression; historical validation/ai158.json contains the previous defect reproduction.','No physical Android or original closed-source executable comparison.'])
 (ROOT/'validation/ai-retained159.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
