#!/usr/bin/env python3
"""Inspect retail cliff terrain, sight, range and actual rifle hit/miss damage."""
from pathlib import Path
import argparse,hashlib,json,os,re,shlex,subprocess,tarfile,time
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--development',action='store_true');a=p.parse_args()
 out=R/'build-native/cliff170';out.mkdir(parents=True,exist_ok=True);(out/'runtime').mkdir(exist_ok=True)
 
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(R/'native-engine'/s)for s in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[R/'tests/native_cliff170.cpp',R/'native/generated/wasm_backend.cpp']
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=R)
 deps={Path(__file__).resolve(),R/'vendor/libsmacker/smacker.c',R/'vendor/openbw-469d2037e2fd-no-external-bot.tar.gz'}
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((R/name).resolve())

 def function(text,name):
  match=re.search(r'\n\t[^\n;]*\b'+name+r'\([^\n]*\)\s*(?:const\s*)?\{',text)
  assert match,name
  start=text.index('{',match.start());depth=0
  for i in range(start,len(text)):
   depth+=(text[i]=='{')-(text[i]=='}')
   if depth==0:return text[match.start():i+1]
  raise AssertionError(name)
 with tarfile.open(R/'vendor/openbw-469d2037e2fd-no-external-bot.tar.gz') as archive:
  name=next(n for n in archive.getnames() if Path(n).name=='bwgame.h')
  upstream=archive.extractfile(name).read().decode()
 current=(R/'native-engine/bwgame.h').read_text();unchanged={}
 for name in ('weapon_max_range','unit_target_miss_chance','unit_dodge_chance','unit_can_see_target','try_attack_something','initialize_bullet'):
  old,new=function(upstream,name),function(current,name)
  assert old==new,'Combat function differs from upstream: '+name
  unchanged[name]=hashlib.sha256(new.encode()).hexdigest()
 before={str(f.relative_to(R)):sha(f)for f in deps if f.is_relative_to(R)}
 translated=[]
 for i,u in enumerate(units):
  f=out/f'input{i}.ii';subprocess.run([cxx,*flags,'-E',u,'-o',f],check=True);translated.append(f)
 subprocess.run(['gcc','-O2','-c',R/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 start=time.monotonic()
 with (out/'compile.log').open('w')as log:
  rc=subprocess.run([cxx,'-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',out/'cliff170'],stdout=log,stderr=subprocess.STDOUT).returncode
 if rc:raise RuntimeError((out/'compile.log').read_text()[-8000:])
 run=subprocess.run([out/'cliff170',a.data.resolve(),out],cwd=out/'runtime',text=True,capture_output=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 changed=[n for n,h in before.items()if sha(R/n)!=h]
 if a.development:print('Development pass; modified during build:',changed);return
 assert not changed,changed
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')))
 report={'passed':True,'build':170,'result':result,'sourceSha256':before,'executableSha256':sha(out/'cliff170'),'privateDataSha256':{n:sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq','BroodWar.mpq')},'seconds':time.monotonic()-start,'physicalAndroidTested':False,'scope':'Retail Protoss5 terrain, visibility/retaliation, range boundaries and exhaustive rifle miss/damage behavior; no production changes.', 'upstreamUnchangedFunctions':unchanged, 'combat':json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('COMBAT '))), 'terrainSamples':[dict(x=int(m[1]),y=int(m[2]),height=int(m[3]),tile=int(m[4])) for m in re.finditer(r'POINT (\d+) (\d+) h=(\d+) tile=(\d+)',run.stdout)], 'exactUserSaveReplayed':False}
 (R/'validation/cliff170.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
