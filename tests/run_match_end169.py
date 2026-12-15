#!/usr/bin/env python3
"""Build and exercise actual multiplayer elimination/view predicates with external data."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--development',action='store_true');a=p.parse_args()
 out=R/'build-native/match-end169';out.mkdir(parents=True,exist_ok=True);(out/'runtime').mkdir(exist_ok=True)
 subprocess.run(['python3',R/'tests/create_observer159.py',out/'maps'],check=True)
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(R/'native-engine'/s)for s in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[R/'tests/native_match_end169.cpp',R/'native/generated/wasm_backend.cpp']
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=R)
 deps={Path(__file__).resolve(),R/'patches/native-match-end169.patch',R/'tests/create_observer159.py',R/'tests/create_ums_fixtures89.py',R/'vendor/libsmacker/smacker.c'}
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((R/name).resolve())
 before={str(f.relative_to(R)):sha(f)for f in deps if f.is_relative_to(R)}
 translated=[]
 for i,u in enumerate(units):
  f=out/f'input{i}.ii';subprocess.run([cxx,*flags,'-E',u,'-o',f],check=True);translated.append(f)
 subprocess.run(['gcc','-O2','-c',R/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 start=time.monotonic()
 with (out/'compile.log').open('w')as log:
  rc=subprocess.run([cxx,'-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',out/'match-end169'],stdout=log,stderr=subprocess.STDOUT).returncode
 if rc:raise RuntimeError((out/'compile.log').read_text()[-8000:])
 run=subprocess.run([out/'match-end169',a.data.resolve(),out/'maps'],cwd=out/'runtime',text=True,capture_output=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 changed=[n for n,h in before.items()if sha(R/n)!=h]
 if a.development:print('Development pass; modified during build:',changed);return
 assert not changed,changed
 result=json.loads(next(line[7:]for line in run.stdout.splitlines()if line.startswith('RESULT ')))
 report={'passed':True,'build':169,'result':result,'sourceSha256':before,'executableSha256':sha(out/'match-end169'),'privateDataSha256':{n:sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')},'seconds':time.monotonic()-start,'physicalAndroidTested':False,'scope':'Production native multiplayer init, ordinary melee trigger elimination, two human plus computer continuation, isolated defeated-view input guards, remote commands, snapshot restore/notice deduplication, correct final winner mask, 1v1, shared-victory and team survivors, UMS exclusion, quit/drop, recorded replay elimination and rewind/seek deduplication.'}
 (R/'validation/match-end169.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
