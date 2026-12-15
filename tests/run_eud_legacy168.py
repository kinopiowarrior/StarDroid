#!/usr/bin/env python3
"""Export actual delivered161 replay/schema25 traces; verify current168 parity."""
from pathlib import Path
import argparse,datetime,hashlib,json,os,shlex,subprocess,sys,zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='a392420bef2cee459c863738b21b754be9bd76a2bfbeee92c8f998bffdaf02a6'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--baseline',type=Path,required=True);p.add_argument('--baseline-archive',type=Path,required=True);p.add_argument('--data',type=Path,required=True);p.add_argument('--phase',choices=('export','verify','all'),default='all');a=p.parse_args()
 baseline=a.baseline.resolve();assert sha(a.baseline_archive)==BASE_SHA
 inputs={str((a.data/name).resolve()):sha(a.data/name) for name in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')}
 out=ROOT/'build-native/poker168/legacy';out.mkdir(parents=True,exist_ok=True);fixtures=out.parent/'legacy-fixtures';artifacts=out/'artifacts';steps=[]
 def run(label,cmd,timeout=1800):
  cmd=list(map(str,cmd));log=out/(label+'.log')
  with log.open('w') as f:r=subprocess.run(cmd,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
  text=log.read_text();steps.append({'name':label,'command':cmd,'returnCode':r.returncode,'logSha256':sha(log)})
  if r.returncode:raise RuntimeError(label+' failed: '+text[-8000:])
  print(label+' PASS',flush=True);return text
 flags=['-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER']
 source=ROOT/'tests/native_eud_legacy168.cpp';cxx=os.environ.get('CXX','g++')
 def build(stage,label,baseline_mode):
  include=['-I'+str(stage/x) for x in ('native-engine','native-engine/ui','native-engine/web')]
  define='-DSTARDROID_BASELINE_RUNTIME="'+str(stage/'native/runtime.cpp')+'"'
  units=[source,stage/'native/generated/wasm_backend.cpp']
  deps=run(label+'-deps',[cxx,*flags,*include,define,'-MM',*units]);sources={}
  for line in deps.replace('\\\n',' ').splitlines():
   for token in shlex.split(line.partition(':')[2]):
    path=Path(token);path=path if path.is_absolute() else ROOT/path
    if path.is_file():sources[str(path.resolve())]=sha(path)
  sources[str(stage/'vendor/libsmacker/smacker.c')]=sha(stage/'vendor/libsmacker/smacker.c')
  sources[str(Path(__file__).resolve())]=sha(__file__);sources[str(ROOT/'tests/create_eud_legacy168.py')]=sha(ROOT/'tests/create_eud_legacy168.py')
  if baseline_mode:
   with zipfile.ZipFile(a.baseline_archive) as z:
    manifest=json.loads(z.read('StarDroid-1.8.25/NATIVE-BUILD.json'))
    for n,d in sources.items():
     path=Path(n)
     if path.is_relative_to(baseline):
      rel=str(path.relative_to(baseline))
      expected=manifest['preparedEngineSources'][rel.removeprefix('native-engine/')] if rel.startswith('native-engine/') else hashlib.sha256(z.read('StarDroid-1.8.25/'+rel)).hexdigest()
      assert expected==d,'Immutable baseline changed: '+n
  translated=[]
  for i,unit in enumerate(units):
   pp=out/(label+'-'+str(i)+'.ii');run(label+'-preprocess'+str(i),[cxx,*flags,*include,define,'-E',unit,'-o',pp]);translated.append(pp)
  assert all(sha(n)==d for n,d in sources.items()),'Sources changed while freezing compiler input'
  obj=out/(label+'-smacker.o');run(label+'-smacker',['gcc','-O2','-c',stage/'vendor/libsmacker/smacker.c','-o',obj])
  binary=out/label;run(label+'-build',[cxx,'-std=c++17','-O1','-g0','-pthread',*translated,obj,'-o',binary])
  assert all(sha(n)==d for n,d in sources.items()),'Sources changed during compilation'
  return {'sourceSha256':sources,'binarySha256':sha(binary),'preprocessedSha256':{str(n):sha(n) for n in translated},'baselineArchiveSha256':BASE_SHA if baseline_mode else None},binary
 if a.phase in ('export','all'):
  run('create-fixtures',[sys.executable,ROOT/'tests/create_eud_legacy168.py',fixtures])
  proof,binary=build(baseline,'baseline161',True)
  output=run('export161',[binary,'export',a.data.resolve(),fixtures,artifacts]);print(output,end='')
  proof['passed']=True;proof['build']=168;proof['sourceEngine']=161;proof['schema']=25;proof['fixtures']={p.name:sha(p) for p in fixtures.iterdir() if p.is_file()};proof['artifacts']={p.name:sha(p) for p in artifacts.iterdir() if p.is_file()};proof['steps']=steps
  assert all(sha(n)==d for n,d in inputs.items()),'Original assets changed during export'
  proof['inputSha256']=inputs
  (out/'export161.json').write_text(json.dumps(proof,indent=2)+'\n')
 if a.phase in ('verify','all'):
  exported=json.loads((out/'export161.json').read_text());assert exported['passed'] and exported['baselineArchiveSha256']==BASE_SHA
  assert exported['inputSha256']==inputs,'Legacy export used different original assets'
  for n,d in exported['sourceSha256'].items():assert sha(n)==d,'Exporter input changed'
  for n,d in exported['fixtures'].items():assert sha(fixtures/n)==d,'Fixture changed'
  for n,d in exported['artifacts'].items():assert sha(artifacts/n)==d,'Genuine legacy artifact changed'
  proof,binary=build(ROOT,'candidate168',False)
  output=run('verify168',[binary,'verify',a.data.resolve(),fixtures,artifacts]);print(output,end='')
  summary=json.loads(next(line[7:] for line in output.splitlines() if line.startswith('RESULT ')))
  assert summary['passed'] and all(sha(n)==d for n,d in proof['sourceSha256'].items())
  assert all(sha(n)==d for n,d in inputs.items()),'Original assets changed during validation'
  report={'passed':True,'build':168,'baselineSourceSha256':BASE_SHA,'sourceStableDuringRun':True,'sourceSha256':proof['sourceSha256'],'baselineExport':exported,'compiled':proof,'results':summary,'steps':steps,'fixturesSha256':exported['fixtures'],'artifactsSha256':exported['artifacts'],'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'limitations':['Actual native runtime with user-supplied Classic assets on host; no physical Android test.','Two authored CC0 maps exercise targeted legacy semantics, not every possible EUD map.']}
  report['inputSha256']=inputs
  (ROOT/'validation/eud-legacy168.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
