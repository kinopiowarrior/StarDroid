#!/usr/bin/env python3
"""Read-only observer summaries against production engine types and external data."""
from pathlib import Path
import argparse,hashlib,json,os,shlex,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--development',action='store_true');a=p.parse_args()
 out=ROOT/'build-native/observer-stats159';out.mkdir(parents=True,exist_ok=True)
 subprocess.run(['python3',ROOT/'tests/create_ai_teams115.py','--output-dir',out/'maps'],check=True,capture_output=True)
 alias=out/'runtime/app/src/main/assets/native/weave.scx';alias.parent.mkdir(parents=True,exist_ok=True)
 if alias.is_symlink():alias.unlink()
 alias.symlink_to(out/'maps/ai-teams115-4.scx')
 flags=['-std=c++17','-O0','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d)for d in ('','ui','web')]]
 cxx=os.environ.get('CXX','g++');units=[ROOT/'tests/native_observer_stats159.cpp',ROOT/'native/generated/wasm_backend.cpp']
 deps={Path(__file__).resolve(),ROOT/'vendor/libsmacker/smacker.c',ROOT/'tests/create_ai_teams115.py',ROOT/'tests/create_ums_fixtures89.py'}
 raw=subprocess.check_output([cxx,*flags,'-MM','-MT','deps',*map(str,units)],text=True,cwd=ROOT)
 for line in raw.replace('\\\n',' ').splitlines():
  for name in shlex.split(line.partition(':')[2]):deps.add((ROOT/name).resolve())
 before={str(f.relative_to(ROOT)):sha(f)for f in deps if f.is_relative_to(ROOT)}
 translated=[]
 for i,u in enumerate(units):
  path=out/f'input{i}.ii';subprocess.run([cxx,*flags,'-E',u,'-o',path],check=True);translated.append(path)
 subprocess.run(['gcc','-O2','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
 start=time.monotonic()
 with (out/'compile.log').open('w')as log:
  build=subprocess.run(['flock','/tmp/stardroid-compile159.lock',cxx,'-std=c++17','-O0','-g0','-pthread',*translated,out/'smacker.o','-o',out/'stats159'],stdout=log,stderr=subprocess.STDOUT)
 if build.returncode:raise RuntimeError((out/'compile.log').read_text()[-8000:])
 run=subprocess.run([out/'stats159',a.data.resolve()],cwd=out/'runtime',text=True,capture_output=True);(out/'run.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr);run.check_returncode()
 changed=[name for name,h in before.items()if sha(ROOT/name)!=h]
 if a.development:
  print('Development pass; current-source changes:',changed);return
 assert not changed,'Production source changed during run: '+repr(changed)
 result=json.loads(next(s[7:]for s in run.stdout.splitlines()if s.startswith('RESULT ')))
 report={'passed':True,'build':159,'result':result,'sourceSha256':before,'seconds':time.monotonic()-start,'executableSha256':sha(out/'stats159'),'privateDataSha256':{n:sha(a.data/n)for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')},'scope':'Compiled production engine stats against original external data plus generated terrain; constructed production/morph/upgrade states, all queue entries, no worker destination or child double counts, army exclusions, UTF-8 metadata and full world/RNG/action immutability.','limits':['Native state is deliberately constructed; not a physical Android UI run.']}
 (ROOT/'validation/observer-stats159.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
